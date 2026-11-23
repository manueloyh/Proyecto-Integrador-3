#include "p3_local.h"
/* QUERY STATUS bit0 inhibits this bench. Bit1 is a lamp diagnostic: retain
 * it in gear_status/history, but allow a deliberate switch ON to be attempted.
 * A successful exchange does not certify a healthy lamp or visible light. */
#define LOCAL_GEAR_FAILURE 0x01u
volatile P3Local g_p3_local[P3_LOCAL_CHANNELS];
void p3_local_init(volatile P3Local *s, uint32_t now, unsigned address) {
    *s = (P3Local){.version=1, .address=address, .phase=LOCAL_START_OFF, .stable_closed=1,
        .candidate_since_ms=now, .on_level=160, .sent=0x100u, .actual=0x100u,
        .output_matches=0x100u, .gear_status=0x100u, .fade_time_rate=0x100u,
        .last_result=P3_NOT_RUN, .next_io_ms=now,
        .fade_code=0x100u, .fade_result=P3_NOT_RUN, .fade_before=0x100u};
}
void p3_local_sample(volatile P3Local *s, uint32_t now, bool closed) {
    s->raw_closed=closed;
    if (!s->samples || s->candidate_closed!=(unsigned)closed) {
        s->candidate_closed=closed;
        s->candidate_since_ms=now;
    }
    if (now-s->candidate_since_ms>=P3_LOCAL_DEBOUNCE_MS) {
        s->stable_closed=closed;
        if (!closed) s->released=1;
    }
    ++s->samples;
}
static void observed(volatile P3Local *s) {
    s->actual=g_p3_driver.actual_level;
    s->gear_status=g_p3_driver.gear_status;
}
static void record(volatile P3Local *s, uint32_t now) {
    s->output_matches=s->actual<255 ? ((s->requested>0)==(s->actual>0)) : 0x100u;
    unsigned n=s->history_next;
    s->history[n]=(P3LocalReading){now,s->requested,s->sent,s->actual,s->gear_status,s->last_result};
    s->history_next=(n+1u)%P3_LOCAL_HISTORY;
    if (s->history_count<P3_LOCAL_HISTORY) ++s->history_count;
}
static void failed(volatile P3Local *s, P3Result error, uint32_t now) {
    ++s->faults;
    s->last_result=error;
    s->actual=s->sent=s->gear_status=0x100u;
    s->requested=0;
    s->released=0; /* no automatic relight with a held switch */
    s->phase=LOCAL_START_OFF;
    s->next_io_ms=now+P3_LOCAL_POLL_MS;
    record(s,now);
}
void p3_local_step(volatile P3Local *s, P3Port port, volatile P3Mailbox *box) {
    if (!s || !box || !port.millis || !port.exchange || !port.wait_ms) return;
    if (s->phase==LOCAL_STOPPED) return;
    uint32_t now=port.millis(port.context);
    if (s->stop) {
        ++box->run_id;
        P3Result result=p3_set_output(port,box,s->address,0);
        s->requested=0; s->last_result=result;
        s->sent=result==P3_OK ? 0 : 0x100u;
        observed(s); ++s->updates;
        s->phase=LOCAL_STOPPED;
        record(s,port.millis(port.context));
        return;
    }
    if (s->phase==LOCAL_START_OFF && (int32_t)(now-s->next_io_ms)<0) return;
    if (s->phase==LOCAL_START_OFF) {
        ++box->run_id;
        P3Result result=p3_set_output(port,box,s->address,0);
        now=port.millis(port.context);
        if (result!=P3_OK) { failed(s,result,now); return; }
        observed(s); s->sent=0; s->last_result=P3_OK; ++s->updates;
        s->last_io_ms=now; s->phase=LOCAL_PROFILE;
        record(s,now);
        return;
    }
    if (s->phase==LOCAL_PROFILE) {
        ++box->run_id;
        P3Result result=p3_query_driver(port,box,s->address,true);
        now=port.millis(port.context);
        if (result!=P3_OK) { failed(s,result,now); return; }
        s->minimum=g_p3_driver.minimum;
        s->maximum=g_p3_driver.maximum<P3_LOCAL_LEVEL_MAX ? g_p3_driver.maximum : P3_LOCAL_LEVEL_MAX;
        s->fade_time_rate=g_p3_driver.fade_time_rate;
        observed(s);
        if (!s->minimum || s->minimum>s->maximum || g_p3_driver.maximum>254u ||
            !s->on_level || s->on_level>P3_LOCAL_LEVEL_MAX || (s->gear_status&LOCAL_GEAR_FAILURE)) {
            failed(s,P3_VERIFY_FAILED,now); return;
        }
        /* Target enables the short fade. One setup attempt per boot/channel:
         * after an error, normal OFF recovery can resume on the existing fade,
         * with fade_result retained for diagnosis; never loop EEPROM writes. */
        if (s->fade_code>=1u && s->fade_code<=15u && !s->fade_attempted) {
            s->fade_before=s->fade_time_rate;
            s->fade_attempted=1;
            ++box->run_id;
            result=p3_set_fade_time(port,box,s->address,s->fade_code);
            s->fade_result=result;
            now=port.millis(port.context);
            if (result!=P3_OK) { failed(s,result,now); return; }
            s->fade_time_rate=g_p3_driver.fade_time_rate;
        }
        s->phase=LOCAL_WAIT_RELEASE; s->last_result=P3_OK; s->last_io_ms=now;
        record(s,now);
        return;
    }
    if (s->phase==LOCAL_WAIT_RELEASE && s->released && s->samples)
        s->phase=LOCAL_ACTIVE;
    unsigned desired=0;
    if (s->phase==LOCAL_ACTIVE && s->stable_closed) {
        if (!s->on_level || s->on_level>P3_LOCAL_LEVEL_MAX) {
            failed(s,P3_BAD_COMMAND,now); return;
        }
        desired=s->on_level<s->minimum ? s->minimum :
                s->on_level>s->maximum ? s->maximum : s->on_level;
    }
    s->requested=desired;
    s->output_matches=s->actual<255 ? ((desired>0)==(s->actual>0)) : 0x100u;
    bool change=s->sent==0x100u || desired!=s->sent || (!desired && s->actual!=0);
    if (change && (!desired || now-s->last_io_ms>=P3_LOCAL_UPDATE_MS)) {
        ++box->run_id;
        P3Result result=p3_set_output(port,box,s->address,desired);
        now=port.millis(port.context);
        if (result!=P3_OK) { failed(s,result,now); return; }
        observed(s);
        if (s->gear_status&LOCAL_GEAR_FAILURE) { failed(s,P3_VERIFY_FAILED,now); return; }
        s->sent=desired; s->last_result=P3_OK; ++s->updates; s->last_io_ms=now;
        record(s,now);
    } else if (now-s->last_io_ms>=P3_LOCAL_POLL_MS) {
        ++box->run_id;
        P3Result result=p3_query_driver(port,box,s->address,false);
        now=port.millis(port.context);
        if (result!=P3_OK) { failed(s,result,now); return; }
        observed(s); ++s->polls; s->last_io_ms=now; s->last_result=P3_OK;
        if (s->gear_status&LOCAL_GEAR_FAILURE) failed(s,P3_VERIFY_FAILED,now);
        else record(s,now);
    }
}

void p3_local_service(volatile P3Local channels[P3_LOCAL_CHANNELS], P3Port port,
                      volatile P3Mailbox *box) {
    for (unsigned i=0; i<P3_LOCAL_CHANNELS; ++i) {
        unsigned level = p3_pot_level(&g_p3_pot, channels[i].minimum, channels[i].maximum);
        if (level != P3_POT_LEVEL_UNKNOWN) channels[i].on_level = level;
    }
    for (unsigned i=0; i<P3_LOCAL_CHANNELS; ++i)
        p3_local_step(&channels[i], port, box);
}
