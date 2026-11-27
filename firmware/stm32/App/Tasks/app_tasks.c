#include "app_tasks.h"
#include "board.h"
#include "bench_mapping.h"
#include "host_ingress.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>

typedef enum { EV_DALI,EV_COMMAND,EV_SESSION } EventKind;
typedef struct {
    EventKind kind; uint32_t epoch; bool online; uint16_t source;
    ShbKnxEvent command; ShbDaliEvent dali;
} GatewayEvent;
typedef struct { uint8_t channel; bool on,response; uint32_t epoch,revision; uint16_t source; } Feedback;
volatile ShbRtosStatus g_shb_rtos={.version=1};
ShbGateway g_shb_gateway;
static ShbInputs inputs;
static ShbDaliExecutor executor;
static ShbLocalEdit edits[2];
static ShbActuation outputs[2];
static bool output_pending[2];
static uint8_t ready_mask;
static uint32_t input_sample_ms,submitted[2],query_revision[2],session_epoch;
static uint32_t feedback_revision[2];
static uint16_t source_address;
static bool session_online,query_pending[2];
typedef struct { uint32_t epoch; uint16_t source; bool online; } HostSnapshot;
static HostSnapshot host_snapshot;
static QueueHandle_t gateway_queue,dali_queue,knx_queue;
static StaticQueue_t gateway_qcb,dali_qcb,knx_qcb;
static uint8_t gateway_storage[24*sizeof(GatewayEvent)],dali_storage[4*sizeof(ShbActuation)],knx_storage[8*sizeof(Feedback)];
static StaticTask_t tcb[4],idle_tcb;
static StackType_t stack_inputs[192],stack_knx[384],stack_gateway[320],stack_dali[512],idle_stack[128];
static TaskHandle_t handles[4];
static uint32_t stack_sample_ms;
static unsigned stack_sample_index;
static ShbKvtParser parser;
static bool knx_online,session_publish_pending,tx_wait,tx_fault;
static uint32_t knx_epoch,tx_started;
static uint16_t knx_source;
static uint8_t tx_seq,next_seq;
static bool result_pending;
static GatewayEvent deferred_result;
static void peak(QueueHandle_t q,unsigned id) {
    uint32_t n=uxQueueMessagesWaiting(q); if(n>g_shb_rtos.queue_peak[id]) g_shb_rtos.queue_peak[id]=n;
}
static bool send(QueueHandle_t q,const void *item,unsigned id) {
    if(xQueueSend(q,item,0)!=pdPASS) { ++g_shb_rtos.queue_full[id]; return false; }
    peak(q,id); return true;
}
void shb_tasks_init(void) {
    const ShbChannelConfig disabled[2]={{0},{0}};
    memset(&inputs,0,sizeof(inputs)); memset(edits,0,sizeof(edits));
    memset(outputs,0,sizeof(outputs)); memset(output_pending,0,sizeof(output_pending));
    memset(submitted,0,sizeof(submitted)); memset(query_pending,0,sizeof(query_pending));
    ready_mask=0; input_sample_ms=0; session_epoch=0; session_online=false;
    stack_sample_ms=0; stack_sample_index=0;
    knx_online=session_publish_pending=tx_wait=tx_fault=result_pending=false; knx_epoch=0;
    host_snapshot=(HostSnapshot){0};
    next_seq=0; memset(&parser,0,sizeof(parser));
    g_shb_rtos=(ShbRtosStatus){.version=1};
    configASSERT(shb_gateway_init(&g_shb_gateway,disabled,SHB_RELATIVE_TRAVEL_MS));
    shb_inputs_init(&inputs); shb_dali_init(&executor,shb_board_dali());
    p3_pot_init(&g_p3_pot, P3_POT_DEFAULT_MIN, P3_POT_DEFAULT_MAX, P3_POT_DEFAULT_REVERSED);
    gateway_queue=xQueueCreateStatic(24,sizeof(GatewayEvent),gateway_storage,&gateway_qcb);
    dali_queue=xQueueCreateStatic(4,sizeof(ShbActuation),dali_storage,&dali_qcb);
    knx_queue=xQueueCreateStatic(8,sizeof(Feedback),knx_storage,&knx_qcb);
    configASSERT(gateway_queue && dali_queue && knx_queue);
}
void shb_inputs_step(uint32_t now) {
    ++g_shb_rtos.iterations[0]; bool j1,j2; shb_board_inputs(now,&j1,&j2);
    if(now-input_sample_ms<5) return;
    input_sample_ms=now;
    taskENTER_CRITICAL(); uint8_t ready=ready_mask; taskEXIT_CRITICAL();
    shb_inputs_sample(&inputs,now,j1,j2,ready,&g_p3_pot);
    taskENTER_CRITICAL(); memcpy(edits,inputs.edit,sizeof(edits)); taskEXIT_CRITICAL();
}
static void receive(void *ctx,const ShbKvtFrame *f) {
    uint32_t now=*(uint32_t *)ctx;
    if(!knx_online || tx_fault) return;
    if(f->type==3) {
        if(!tx_wait || f->seq!=tx_seq || f->length!=1 || f->payload[0]>2) return;
        tx_wait=false;
        if(f->payload[0]!=0) { tx_fault=true; ++g_shb_rtos.tx_negative; }
        return;
    }
    ShbKnxGroup group; ShbKnxEvent mapped;
    if(f->type!=1 || !shb_knx_decode(f->payload,f->length,&group) ||
       !shb_knx_map(&shb_bench_mapping,&group,&mapped)) { ++g_shb_rtos.invalid_frames; return; }
    (void)now;
    GatewayEvent e={.kind=EV_COMMAND,.epoch=knx_epoch,.command=mapped};
    (void)send(gateway_queue,&e,0);
}
void shb_knx_step(uint32_t now) {
    ++g_shb_rtos.iterations[1]; uint32_t epoch=0; uint16_t source=0;
    bool online=shb_board_host_session(&epoch,&source);
    if(online!=knx_online || epoch!=knx_epoch || source!=knx_source) {
        knx_online=online; knx_epoch=epoch; knx_source=source;
        shb_kvt_reset(&parser); tx_wait=tx_fault=false; session_publish_pending=true;
        /* Sequence does not reset on reconnect; stale frames cannot confirm a new TX immediately. */
        (void)xQueueReset(knx_queue);
    }
    taskENTER_CRITICAL(); host_snapshot=(HostSnapshot){knx_epoch,knx_source,knx_online && !tx_fault}; taskEXIT_CRITICAL();
    if(session_publish_pending) {
        GatewayEvent e={.kind=EV_SESSION,.epoch=knx_epoch,.online=knx_online && !tx_fault,.source=knx_source};
        if(!send(gateway_queue,&e,0)) return;
        session_publish_pending=false;
    }
    if(!online) return;
    if(tx_fault) { shb_board_host_abort(); return; } /* Require a fresh verified session. */
    uint8_t bytes[64]; size_t n=shb_board_host_read(bytes,sizeof(bytes));
    if(n) shb_kvt_feed(&parser,bytes,n,now,receive,&now);
    shb_kvt_poll(&parser,now,receive,&now);
    if(tx_wait && now-tx_started>=1000u) { tx_wait=false; tx_fault=true; ++g_shb_rtos.tx_timeouts; }
    if(tx_fault) {
        taskENTER_CRITICAL(); host_snapshot.online=false; taskEXIT_CRITICAL();
        GatewayEvent e={.kind=EV_SESSION,.epoch=knx_epoch,.online=false};
        if(!send(gateway_queue,&e,0)) session_publish_pending=true;
        return;
    }
    Feedback f;
    if(!tx_wait && xQueueReceive(knx_queue,&f,0)==pdPASS && f.epoch==knx_epoch) {
        taskENTER_CRITICAL(); bool current=f.revision==feedback_revision[f.channel]; taskEXIT_CRITICAL();
        if(!current) { ++g_shb_rtos.feedback_dropped; return; }
        ShbKvtFrame frame={.type=2,.seq=next_seq++};
        ShbKnxGroup group={f.source,shb_bench_mapping.channel[f.channel].ga[SHB_STATE_ONOFF],
            f.response?SHB_GROUP_RESPONSE:SHB_GROUP_WRITE,1,f.on?1:0};
        frame.length=(uint8_t)shb_knx_encode(&group,frame.payload);
        uint8_t encoded[SHB_KVT_FRAME]; size_t length=shb_kvt_encode(&frame,encoded);
        if(length && shb_board_host_write(encoded,length)) { tx_wait=true; tx_seq=frame.seq; tx_started=now; }
        else { tx_fault=true; ++g_shb_rtos.tx_negative; }
    }
}
static void feedback(uint8_t id,bool response) {
    ShbChannelState *s=&g_shb_gateway.channel[id];
    if(!session_online || !s->on_valid) return;
    Feedback f={id,s->observed_on,response,session_epoch,s->revision,source_address};
    if(!send(knx_queue,&f,2)) ++g_shb_rtos.feedback_dropped;
}
void shb_gateway_step(uint32_t now) {
    ++g_shb_rtos.iterations[2]; ShbLocalEdit snapshot[2];
    taskENTER_CRITICAL(); memcpy(snapshot,edits,sizeof(snapshot)); taskEXIT_CRITICAL();
    taskENTER_CRITICAL(); HostSnapshot host=host_snapshot; taskEXIT_CRITICAL();
    if(host.online!=session_online || host.epoch!=session_epoch || host.source!=source_address) {
        session_online=host.online;session_epoch=host.epoch;source_address=host.source;
        memset(query_pending,0,sizeof(query_pending));
        shb_gateway_host(&g_shb_gateway,session_online,now);
        g_shb_rtos.host_online=session_online;g_shb_rtos.host_epoch=session_epoch;
    }
    /* Input priority is evaluated before a burst of remote commands. */
    for(uint8_t i=0;i<2;++i) (void)shb_gateway_local(&g_shb_gateway,i,&snapshot[i]);
    GatewayEvent e;
    for(unsigned quota=0;quota<8 && xQueueReceive(gateway_queue,&e,0)==pdPASS;++quota) {
        if(e.kind==EV_SESSION) {
            /* Wake-up only: the latest atomic mailbox above is authoritative. */
        } else if(e.kind==EV_COMMAND) {
            if(!session_online || e.epoch!=session_epoch) { ++g_shb_rtos.commands_rejected; continue; }
            ShbKnxEvent *c=&e.command; uint8_t id=c->channel;
            if(c->read) {
                ShbChannelState *s=&g_shb_gateway.channel[id];
                if(!s->ready || (s->operation==SHB_PENDING && (!s->sent_valid || s->sent_revision!=s->revision))) continue;
                ShbActuation query={id,g_shb_gateway.config[id].address,s->target,s->revision};
                if(send(dali_queue,&query,1)) { query_pending[id]=true; query_revision[id]=s->revision; }
            } else {
                uint8_t relative=c->value;
                if(SHB_KNX_VIRTUAL_HOLD_DIMMING && c->object==SHB_CMD_RELATIVE && (relative&7u))
                    relative=(uint8_t)((relative&8u)|1u);
                ShbResult result=c->object==SHB_CMD_ONOFF?
                    shb_gateway_onoff(&g_shb_gateway,id,c->value!=0,now):
                    shb_gateway_relative(&g_shb_gateway,id,relative,now);
                if(result!=SHB_OK) ++g_shb_rtos.commands_rejected;
            }
        } else {
            ShbDaliEvent *d=&e.dali; uint8_t id=d->request.channel;
            if(d->kind==SHB_DALI_PROFILE) {
                ShbChannelConfig c={true,id,(uint8_t)d->minimum,(uint8_t)d->maximum};
                if(shb_gateway_configure(&g_shb_gateway,id,c)) {
                    ShbActuation r={id,id,0,g_shb_gateway.channel[id].revision};
                    (void)shb_gateway_observe(&g_shb_gateway,&r,true,false,true,0,now);
                    submitted[id]=0;
                    /* Old mailbox samples cannot re-select after reinitialization. */
                    g_shb_gateway.channel[id].local_seen=true;
                    g_shb_gateway.channel[id].local_sequence=snapshot[id].sequence;
                }
            } else if(d->kind==SHB_DALI_SENT) {
                if(!shb_gateway_sent(&g_shb_gateway,&d->request,now)) ++g_shb_rtos.stale_results;
            } else if(d->kind==SHB_DALI_OBSERVED) {
                ShbChannelState *s=&g_shb_gateway.channel[id];
                bool fresh=s->revision==d->request.revision && s->target==d->request.level;
                if(!fresh) { ++g_shb_rtos.stale_results; continue; }
                /* Periodic current observations may refresh an already verified revision. */
                s->operation=SHB_PENDING;
                (void)shb_gateway_observe(&g_shb_gateway,&d->request,true,(d->status&4u)!=0,true,(uint16_t)d->actual,now);
                bool response=d->queried && query_pending[id] && query_revision[id]==s->revision;
                feedback(id,response); if(response) query_pending[id]=false;
            } else if(d->kind==SHB_DALI_FAULT) {
                shb_gateway_recover(&g_shb_gateway,id); submitted[id]=0; query_pending[id]=false;
                taskENTER_CRITICAL(); output_pending[id]=false; taskEXIT_CRITICAL();
            }
        }
    }
    shb_gateway_tick(&g_shb_gateway,now);
    uint8_t ready=0;
    for(uint8_t i=0;i<2;++i) {
        ShbActuation r;
        if(g_shb_gateway.channel[i].ready) {
            ready|=(uint8_t)(1u<<i);
            if(shb_gateway_target(&g_shb_gateway,i,now,&r) && submitted[i]!=r.revision) {
                taskENTER_CRITICAL(); outputs[i]=r; output_pending[i]=true; taskEXIT_CRITICAL();
                submitted[i]=r.revision;
            }
        }
    }
    taskENTER_CRITICAL(); ready_mask=ready;
    for(unsigned i=0;i<2;++i) feedback_revision[i]=g_shb_gateway.channel[i].revision;
    taskEXIT_CRITICAL(); g_shb_rtos.ready_mask=ready;
}
void shb_dali_step_task(uint32_t now) {
    ++g_shb_rtos.iterations[3];
    if(result_pending) {
        if(!send(gateway_queue,&deferred_result,0)) return;
        result_pending=false;
    }
    for(unsigned i=0;i<2;++i) {
        ShbActuation r; bool pending;
        taskENTER_CRITICAL(); pending=output_pending[i]; r=outputs[i]; output_pending[i]=false; taskEXIT_CRITICAL();
        if(pending) (void)shb_dali_submit(&executor,r,now);
    }
    ShbActuation query;
    for(unsigned i=0;i<4 && xQueueReceive(dali_queue,&query,0)==pdPASS;++i) (void)shb_dali_query(&executor,query);
    ShbDaliEvent e;
    if(shb_dali_step(&executor,now,&e)) {
        unsigned id=e.request.channel;
        if((e.kind==SHB_DALI_PROFILE || e.kind==SHB_DALI_FAULT) && !(g_shb_rtos.init_done_mask & (1u<<id))) {
            if(e.kind==SHB_DALI_FAULT) g_shb_rtos.init_failed_mask|=1u<<id;
            g_shb_rtos.init_done_mask|=1u<<id;
        }
        g_shb_rtos.dali_last_result[id]=e.kind==SHB_DALI_FAULT?e.result:P3_OK;
        if(e.kind==SHB_DALI_FAULT) ++g_shb_rtos.dali_faults[id];
        deferred_result=(GatewayEvent){.kind=EV_DALI,.dali=e};
        if(!send(gateway_queue,&deferred_result,0)) result_pending=true;
    }
    for(unsigned i=0;i<2;++i) g_shb_rtos.dali_phase[i]=executor.channel[i].phase;
    g_shb_rtos.dali_operations=executor.operations; g_shb_rtos.dali_expired=executor.expired;
}
static void input_task(void *p) { (void)p; for(;;) { shb_inputs_step(shb_board_millis()); vTaskDelay(1); } }
static void knx_task(void *p) { (void)p; for(;;) { shb_knx_step(shb_board_millis()); vTaskDelay(1); } }
static void gateway_task(void *p) { (void)p; for(;;) { shb_gateway_step(shb_board_millis()); vTaskDelay(1); } }
static void dali_task(void *p) { (void)p; for(;;) { shb_dali_step_task(shb_board_millis());
    vTaskDelay(1); } }
void shb_tasks_start(void) {
    shb_tasks_init();
    handles[0]=xTaskCreateStatic(input_task,"Task_Inputs",192,0,2,stack_inputs,&tcb[0]);
    handles[1]=xTaskCreateStatic(knx_task,"Task_KNX",384,0,2,stack_knx,&tcb[1]);
    handles[2]=xTaskCreateStatic(gateway_task,"Task_Gateway",320,0,3,stack_gateway,&tcb[2]);
    handles[3]=xTaskCreateStatic(dali_task,"Task_DALI",512,0,3,stack_dali,&tcb[3]);
    for(unsigned i=0;i<4;++i) configASSERT(handles[i]);
    vTaskStartScheduler(); shb_board_panic(2);
}
/* High-water scans are linear in unused stack size. At 8 MHz, scanning all
 * four every DALI iteration can keep priority-2 Inputs/KNX from running.
 * Idle is preemptible by every application task; sample only one stack per
 * 250 ms, without catch-up work after an interval with no idle time. */
void vApplicationIdleHook(void) {
    uint32_t now=shb_board_millis();
    if(now-stack_sample_ms<250u) return;
    stack_sample_ms=now;
    unsigned i=stack_sample_index;
    g_shb_rtos.stack_free[i]=uxTaskGetStackHighWaterMark(handles[i]);
    stack_sample_index=(i+1u)%4u;
}
void vApplicationGetIdleTaskMemory(StaticTask_t **t,StackType_t **s,uint32_t *n) { *t=&idle_tcb; *s=idle_stack; *n=128; }
void vApplicationStackOverflowHook(TaskHandle_t h,char *name) { (void)h;(void)name;shb_board_panic(3); }
