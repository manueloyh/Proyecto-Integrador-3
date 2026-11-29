/* Execute the actual four task iteration bodies with bounded queue/gear doubles.
 * This exercises orchestration, not the ARM context switch or electrical timings. */
#include "../../Software/firmware/stm32/App/Tasks/app_tasks.c"
#include "fakes/gear.h"
#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
static unsigned checks,critical_depth,created,queues,panic_count,stack_calls;
static TaskHandle_t scanned[16];
static jmp_buf task_loop_exit;
static bool stop_task_loop;
static FakeGear gear;
static bool j1,j2,online,pump,auto_confirm;
static uint16_t adc=1000;
static uint32_t host_epoch=1;
static uint8_t rx[2048],last_tx[41]; static size_t rx_used,last_tx_size;
#define CHECK(x) do { ++checks;if(!(x)){fprintf(stderr,"task test line %u: %s\n",__LINE__,#x);exit(1);} }while(0)
void fake_enter(void) { ++critical_depth; }
void fake_exit(void) { CHECK(critical_depth!=0);--critical_depth; }
TaskHandle_t xTaskCreateStatic(void (*fn)(void *),const char *name,uint32_t n,void *ctx,unsigned priority,StackType_t *stack,StaticTask_t *t) {
    (void)ctx; CHECK(fn && name && n>=192 && priority>=2 && stack && t); ++created;return t;
}
void vTaskStartScheduler(void) {}
void vTaskDelay(uint32_t ms) { if(stop_task_loop) longjmp(task_loop_exit,1); gear_advance(&gear,ms); }
TickType_t xTaskGetTickCount(void) { return gear.now; }
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t h) {
    CHECK(critical_depth==0 && h);
    if(stack_calls<16) scanned[stack_calls]=h;
    ++stack_calls;return 42;
}
QueueHandle_t xQueueCreateStatic(unsigned capacity,unsigned size,uint8_t *storage,StaticQueue_t *q) {
    CHECK(capacity && size && storage && q);*q=(StaticQueue_t){capacity,size,0,0,storage};++queues;return q;
}
BaseType_t xQueueSend(QueueHandle_t q,const void *item,TickType_t wait) {
    CHECK(wait==0); if(q->count==q->capacity)return pdFAIL;
    memcpy(q->storage+((q->head+q->count)%q->capacity)*q->size,item,q->size);++q->count;return pdPASS;
}
BaseType_t xQueueReceive(QueueHandle_t q,void *item,TickType_t wait) {
    CHECK(wait==0);if(!q->count)return pdFAIL;
    memcpy(item,q->storage+q->head*q->size,q->size);q->head=(q->head+1)%q->capacity;--q->count;return pdPASS;
}
BaseType_t xQueueReset(QueueHandle_t q) { q->head=q->count=0;return pdPASS; }
UBaseType_t uxQueueMessagesWaiting(QueueHandle_t q) { return q->count; }
bool shb_board_init(void) { return true; }
void shb_board_panic(uint32_t why) { CHECK(why==2);++panic_count; }
uint32_t shb_board_millis(void) { return gear.now; }
P3Port shb_board_dali(void) { return gear_port(&gear); }
void shb_board_inputs(uint32_t now,bool *a,bool *b) {
    if(now%5==0) (void)p3_pot_sample(&g_p3_pot,adc);
    *a=j1;*b=j2;
}
bool shb_board_host_session(uint32_t *epoch,uint16_t *source) { *epoch=host_epoch;*source=0x10ff;return online; }
void shb_board_host_abort(void) {}
size_t shb_board_host_read(uint8_t *bytes,size_t capacity) {
    size_t n=rx_used<capacity?rx_used:capacity;memcpy(bytes,rx,n);memmove(rx,rx+n,rx_used-n);rx_used-=n;return n;
}
bool shb_board_host_write(const uint8_t *bytes,size_t size) {
    CHECK(size<=sizeof(last_tx));memcpy(last_tx,bytes,size);last_tx_size=size;
    if(auto_confirm) {
        ShbKvtFrame f={.type=3,.seq=bytes[4],.length=1,.payload={0}};
        CHECK(rx_used+10<=sizeof(rx));rx_used+=shb_kvt_encode(&f,rx+rx_used);
    }
    return true;
}
static void yield_others(uint32_t now) {
    if(pump) { shb_inputs_step(now);shb_knx_step(now);shb_gateway_step(now); }
}
static void run(unsigned ms) {
    uint32_t until=gear.now+ms;
    while((int32_t)(gear.now-until)<0) {
        shb_inputs_step(gear.now);shb_knx_step(gear.now);shb_gateway_step(gear.now);shb_dali_step_task(gear.now);gear_advance(&gear,1);
    }
    shb_gateway_step(gear.now);
}
static void inject(uint16_t ga,uint8_t value,bool read) {
    ShbKnxGroup group={0x1001,ga,read?SHB_GROUP_READ:SHB_GROUP_WRITE,read?0:4,value};
    ShbKvtFrame frame={.type=1,.seq=9};frame.length=(uint8_t)shb_knx_encode(&group,frame.payload);
    rx_used=shb_kvt_encode(&frame,rx);CHECK(rx_used!=0);
}
static void confirm(void) {
    if(tx_wait) { ShbKvtFrame f={.type=3,.seq=tx_seq,.length=1,.payload={0}};rx_used=shb_kvt_encode(&f,rx);shb_knx_step(gear.now); }
}
int main(void) {
    gear_init(&gear);gear.yield=yield_others;pump=true;
    shb_tasks_start();CHECK(created==4 && queues==3 && panic_count==1);
    CHECK(g_p3_pot.reversed==1); /* Real task initialization uses mounted knob direction. */
    run(2000);CHECK(g_shb_rtos.init_done_mask==3 && g_shb_rtos.init_failed_mask==0);CHECK(g_shb_rtos.ready_mask==3);CHECK(!g_shb_gateway.host_active);
    CHECK(g_shb_rtos.iterations[0]>1000 && g_shb_rtos.iterations[2]>1000);
    CHECK(gear.level[0]==0 && gear.level[1]==0);
    /* KV emits6.25% once then BREAK. Its explicit maintained profile must keep
     * moving after250ms, on both channels, and freeze on either STOP code. */
    CHECK(SHB_KNX_VIRTUAL_HOLD_DIMMING==0 || SHB_KNX_VIRTUAL_HOLD_DIMMING==1);auto_confirm=true;online=true;run(5);
    for(unsigned channel=0;channel<2;++channel) {
        uint16_t ga=channel?7:14;
        inject(ga,13,false);run(1200);
        if(SHB_KNX_VIRTUAL_HOLD_DIMMING) {
            CHECK(g_shb_gateway.channel[channel].relative_active);
            CHECK(gear.level[channel]>g_shb_gateway.config[channel].minimum+10);
        } else {
            CHECK(!g_shb_gateway.channel[channel].relative_active);
            CHECK(gear.level[channel]==shb_position_level(401,g_shb_gateway.config[channel].minimum,g_shb_gateway.config[channel].maximum));
        }
        inject(ga,8,false);run(400);uint8_t held=gear.level[channel];
        run(400);CHECK(gear.level[channel]==held);
        inject(ga,5,false);run(500);CHECK(gear.level[channel]<held);
        inject(ga,0,false);run(400);held=gear.level[channel];
        run(400);CHECK(gear.level[channel]==held);
        inject(ga,13,false);run(4500);
        CHECK(!g_shb_gateway.channel[channel].relative_active);
        CHECK(gear.level[channel]==(SHB_KNX_VIRTUAL_HOLD_DIMMING?g_shb_gateway.config[channel].maximum:
            shb_position_level(401,g_shb_gateway.config[channel].minimum,g_shb_gateway.config[channel].maximum)));
        inject(channel?6:2,0,false);run(400);
    }
    online=false;run(10);auto_confirm=false;last_tx_size=0;
    CHECK(gear.level[0]==0 && gear.level[1]==0);
    /* Read initial OFF must be physically queried, even before the first local output. */
    online=true;run(3);uint32_t before_queries=gear.queries[0];
    inject(3,0,true);run(300);
    CHECK(gear.queries[0]>before_queries && last_tx_size>0);
    ShbKnxGroup returned;
    CHECK(shb_knx_decode(last_tx+7,last_tx[5],&returned));
    CHECK(returned.operation==SHB_GROUP_RESPONSE && returned.destination==3 && returned.value==0);
    confirm(); online=false;run(3);
    /* Physical J2 selects A; J1 selects B; unselected light retains its value. */
    j2=true;run(500);CHECK(gear.level[0]>149 && gear.level[1]==0);uint8_t retained=gear.level[0];
    j2=false;run(100);adc=30;run(200);CHECK(gear.level[0]==retained);
    j1=true;run(500);CHECK(gear.level[1]==230 && gear.level[0]==retained);
    online=true;run(2);CHECK(g_shb_gateway.host_active);
    inject(6,0,false);run(10);CHECK(g_shb_gateway.channel[1].target==230); /* local wins */
    inject(2,0,false);run(500);CHECK(gear.level[0]==0 && gear.level[1]==230);
    confirm();
    j1=false;run(100);inject(7,5,false);run(500);CHECK(gear.level[1]<230 && gear.level[1]>=100);
    confirm();
    /* A fresh GroupRead travels through DALI before emitting GroupResponse. */
    inject(3,0,true);run(300);confirm();run(5);
    CHECK(last_tx_size>0);CHECK(g_shb_gateway.channel[0].on_valid);
    /* Lost TX_CON closes remote gate; locals keep working and no auto reconnect. */
    tx_wait=true;tx_started=gear.now-1001;run(3);CHECK(!g_shb_gateway.host_active);
    run(5);CHECK(!g_shb_gateway.host_active);
    ++host_epoch;run(3);CHECK(g_shb_gateway.host_active);
    /* Queue pressure cannot lose the final local edit/release snapshot. */
    pump=false;GatewayEvent junk={.kind=EV_COMMAND,.epoch=0};
    while(xQueueSend(gateway_queue,&junk,0)==pdPASS) {}
    adc=2000;j2=true;gear_advance(&gear,40);shb_inputs_step(gear.now);
    gear_advance(&gear,40);shb_inputs_step(gear.now);
    CHECK(edits[0].selected);shb_gateway_step(gear.now);CHECK(g_shb_gateway.channel[0].selected);
    pump=true;run(400);CHECK(gear.level[0]==0);
    /* Drop a DALI result into a saturated Gateway queue: retain it, no extra bus IO. */
    pump=false;(void)xQueueReset(gateway_queue);while(xQueueSend(gateway_queue,&junk,0)==pdPASS) {}
    ShbActuation a={0,0,160,g_shb_gateway.channel[0].revision+10};
    CHECK(shb_dali_submit(&executor,a,gear.now));shb_dali_step_task(gear.now);
    CHECK(result_pending);uint32_t frames=gear.frames;shb_dali_step_task(gear.now);CHECK(gear.frames==frames);
    (void)xQueueReset(gateway_queue);shb_dali_step_task(gear.now);CHECK(!result_pending);
    pump=true;run(300);
    /* A dead gear is contained; B and input/KNX/Gateway iterations continue. */
    gear.failed[0]=true;run(2000);CHECK((g_shb_rtos.ready_mask&2u)!=0);CHECK((g_shb_rtos.ready_mask&1u)==0);
    CHECK(g_shb_rtos.dali_faults[0]>0 && g_shb_rtos.dali_last_result[0]!=P3_OK);
    CHECK(critical_depth==0);
    /* A busy DALI task must not scan stacks ahead of the lower-priority host.
     * Force an immediate result backpressure return, then exit its real loop
     * at vTaskDelay. This catches reintroducing high-water scans in the wrapper. */
    (void)xQueueReset(gateway_queue);
    while(xQueueSend(gateway_queue,&junk,0)==pdPASS) {}
    result_pending=true;stop_task_loop=true;
    if(setjmp(task_loop_exit)==0) dali_task(0);
    stop_task_loop=false;CHECK(stack_calls==0);
    /* Idle work is rate limited, one stack per invocation, no catch-up burst. */
    gear.now=0;
    for(unsigned ms=0;ms<=1000;++ms) {
        gear.now=ms;vApplicationIdleHook();
        CHECK(stack_calls<=ms/250);
    }
    CHECK(stack_calls==4);
    for(unsigned i=0;i<4;++i) { CHECK(scanned[i]==handles[i]);CHECK(g_shb_rtos.stack_free[i]==42); }
    for(unsigned i=0;i<100;++i) vApplicationIdleHook();
    CHECK(stack_calls==4);
    gear.now=10000;vApplicationIdleHook();CHECK(stack_calls==5);
    vApplicationIdleHook();CHECK(stack_calls==5);
    /* Unsigned elapsed time preserves the bound across tick wrap. */
    gear.now=UINT32_MAX-100;vApplicationIdleHook();CHECK(stack_calls==6);
    gear.now=148;vApplicationIdleHook();CHECK(stack_calls==6);
    gear.now=149;vApplicationIdleHook();CHECK(stack_calls==7);
    printf("Four production task bodies: %u checks OK; static allocation, mapping, local priority, TX_CON, backpressure, fault isolation (doubles)\n",checks);return 0;
}
