#include "dali_executor.h"
#include <string.h>
static uint32_t millis(void *ctx) { ShbDaliExecutor *s=ctx; return s->wire.millis(s->wire.context); }
static P3Wire exchange(void *ctx,uint16_t word,bool reply,uint8_t *answer) {
    ShbDaliExecutor *s=ctx;
    if (millis(s)-s->operation_started>=SHB_DALI_OPERATION_MS) return P3_TRANSPORT_ERROR;
    return s->wire.exchange(s->wire.context,word,reply,answer);
}
static bool wait(void *ctx,uint32_t duration) {
    ShbDaliExecutor *s=ctx; uint32_t age=millis(s)-s->operation_started;
    return age<SHB_DALI_OPERATION_MS && duration<=SHB_DALI_OPERATION_MS-age && s->wire.wait_ms(s->wire.context,duration);
}
void shb_dali_init(ShbDaliExecutor *s,P3Port port) { memset(s,0,sizeof(*s)); s->wire=port; }
bool shb_dali_submit(ShbDaliExecutor *s,ShbActuation r,uint32_t now) {
    if (r.channel>=2 || r.address!=r.channel || r.level>254 || s->channel[r.channel].phase!=3) return false;
    ShbDaliChannel *c=&s->channel[r.channel];
    if ((c->pending && (int32_t)(r.revision-c->latest.revision)<=0) ||
        (c->monitor && (int32_t)(r.revision-c->sent.revision)<=0)) return false;
    if (!c->pending) c->admitted_ms=now;
    c->latest=r; c->pending=true; return true;
}
bool shb_dali_query(ShbDaliExecutor *s,ShbActuation r) {
    if (r.channel>=2 || r.address!=r.channel || s->channel[r.channel].phase!=3) return false;
    ShbDaliChannel *c=&s->channel[r.channel];
    if (!c->monitor) {
        if (r.level!=0) return false;
        c->sent=r; c->monitor=true;
    }
    if (c->sent.revision!=r.revision) return false;
    c->query=true; return true;
}
static bool failed(ShbDaliExecutor *s,ShbDaliChannel *c,ShbDaliEvent *e,uint32_t error) {
    e->kind=SHB_DALI_FAULT; e->result=error;
    c->phase=0; c->pending=c->monitor=c->query=false; c->retry_ms=millis(s)+1000u;
    return true;
}
bool shb_dali_step(ShbDaliExecutor *s,uint32_t now,ShbDaliEvent *e) {
    if (!s || !e || !s->wire.exchange || !s->wire.millis || !s->wire.wait_ms) return false;
    /* Both pending targets are serviced before deferred observations. Round robin. */
    for (unsigned pass=0;pass<2;++pass) for (unsigned k=0;k<2;++k) {
        unsigned id=(s->cursor+k)%2; ShbDaliChannel *c=&s->channel[id];
        bool init=c->phase<3 && (int32_t)(now-c->retry_ms)>=0;
        bool check=c->monitor && (c->query || now-c->last_check_ms>=1000u ||
             (!c->verified && now-c->sent_ms>=100u && now-c->last_check_ms>=100u));
        bool overdue=c->phase==3 && c->monitor && now-c->last_check_ms>=1000u;
        if (pass==0 ? !c->pending && !init && !overdue : !check || c->phase!=3) continue;
        s->cursor=(uint8_t)((id+1)%2); memset(e,0,sizeof(*e));
        e->request=c->monitor ? c->sent : (ShbActuation){(uint8_t)id,(uint8_t)id,0,0};
        s->operation_started=millis(s); ++s->operations;
        P3Port port={s,exchange,millis,wait}; P3Result r;
        if (init) {
            if (c->phase==0) {
                r=p3_set_output(port,&s->box,id,0);
                if (r!=P3_OK) return failed(s,c,e,r);
                c->phase=1; return false;
            }
            if (c->phase==1) {
                /* At most one fade STORE attempt per boot, including failures. */
                c->phase=2;
                if (!c->fade_attempted) { c->fade_attempted=true; r=p3_set_fade_time(port,&s->box,id,1);
                    if (r!=P3_OK) return failed(s,c,e,r); }
                return false;
            }
            r=p3_query_driver(port,&s->box,id,true);
            if (r!=P3_OK || g_p3_driver.gear_status>255 || (g_p3_driver.gear_status&1u) ||
                (g_p3_driver.fade_time_rate>>4)!=1u || g_p3_driver.actual_level!=0 || (g_p3_driver.gear_status&4u) || !shb_limits_valid(g_p3_driver.minimum,g_p3_driver.maximum))
                return failed(s,c,e,r==P3_OK?P3_VERIFY_FAILED:r);
            e->kind=SHB_DALI_PROFILE; e->minimum=g_p3_driver.minimum; e->maximum=g_p3_driver.maximum;
            e->actual=0; e->status=g_p3_driver.gear_status; c->phase=3; return true;
        }
        if (pass==0 && !overdue) {
            e->request=c->latest; c->pending=false;
            if (now-c->admitted_ms>=SHB_DALI_MAX_AGE_MS) { ++s->expired; return failed(s,c,e,P3_DEADLINE); }
            r=p3_send_output(port,&s->box,id,e->request.level);
            if (r!=P3_OK) return failed(s,c,e,r);
            c->sent=e->request; c->sent_ms=c->last_check_ms=millis(s); c->monitor=true; c->verified=false;
            e->kind=SHB_DALI_SENT; return true;
        }
        r=p3_query_driver(port,&s->box,id,false);
        c->last_check_ms=millis(s); e->queried=c->query;
        e->actual=g_p3_driver.actual_level; e->status=g_p3_driver.gear_status;
        if (r!=P3_OK || e->actual>254 || e->status>255 || (e->status&1u))
            return failed(s,c,e,r==P3_OK?P3_VERIFY_FAILED:r);
        /* Fade is allowed to finish; target is never asserted as observed output. */
        if (e->actual!=c->sent.level && (e->status&0x10u) && now-c->sent_ms<1500u) return false;
        if (e->actual!=c->sent.level || !!(e->status&4u)!=!!e->actual)
            return failed(s,c,e,P3_VERIFY_FAILED);
        c->query=false; c->verified=true; e->kind=SHB_DALI_OBSERVED; return true;
    }
    return false;
}
