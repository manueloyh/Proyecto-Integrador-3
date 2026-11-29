#include "p3_local.h"
/* QUERY STATUS bit0 inhibits this bench. Bit1 is a lamp diagnostic: retain
 * it in gear_status/history, but allow a deliberate switch ON to be attempted.
 * A successful exchange does not certify a healthy lamp or visible light. */
#define LOCAL_GEAR_FAILURE 0x01u
volatile P3Local g_p3_local[P3_LOCAL_CHANNELS];
void p3_local_init(volatile P3Local *s, uint32_t now, unsigned address) {
    *s = (P3Local){.version=1, .address=address, .phase=LOCAL_START_OFF, .stable_closed=1,
        .candidate_since_ms=now, .on_level=0, .sent=0x100u, .actual=0x100u,
        .output_matches=0x100u, .gear_status=0x100u, .fade_time_rate=0x100u,
        .last_result=P3_NOT_RUN, .next_io_ms=now,
        .fade_code=0x100u, .fade_result=P3_NOT_RUN, .fade_before=0x100u};
}
void p3_local_sample(volatile P3Local *s, uint32_t now, bool closed) {
    bool was_closed=s->stable_closed!=0;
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
    bool armed=s->phase==LOCAL_ACTIVE && s->released;
    s->selected=armed && s->stable_closed;
    /* Capture on selection, while selected, and at the debounced falling edge.
     * Freezes the final value even if the foreground is busy or TX is limited. */
    if (armed && (s->stable_closed || was_closed) && g_p3_pot.ready) {
        unsigned position=g_p3_pot.committed_position;
        unsigned off=g_p3_pot.output_off;
        if (!s->edit_valid || s->edit_position!=position || s->edit_off!=off ||
            (!was_closed && s->stable_closed)) {
            s->edit_position=position;
            s->edit_off=off;
            s->edit_valid=1;
            ++s->edit_revision; /* Publish after the complete snapshot. */
        }
    }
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
    s->phase=LOCAL_START_OFF; /* Gate the input producer before invalidating. */
    s->selected=0; s->edit_valid=0; s->applied_revision=s->edit_revision;
    ++s->faults;
    s->last_result=error;
    s->actual=s->sent=s->gear_status=0x100u;
    s->requested=0;
    s->released=0; /* no automatic relight with a held switch */
    s->phase=LOCAL_START_OFF;
    s->next_io_ms=now+P3_LOCAL_POLL_MS;
    record(s,now);
}
static void update_channel(volatile P3Local *s, P3Port port, volatile P3Mailbox *box) {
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
        s->selected=0; s->edit_valid=0;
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
            s->on_level>P3_LOCAL_LEVEL_MAX || (s->gear_status&LOCAL_GEAR_FAILURE)) {
            failed(s,P3_VERIFY_FAILED,now); return;
        }
        /* Target enables the short fade. One setup attempt per boot/channel:
         * after an error, normal OFF recovery can resume on the existing fade,
         * with fade_result retained for diagnosis; never loop EEPROM writes. */
        if (s->fade_code<=15u && !s->fade_attempted) {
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
        s->last_observed_ms=now;
        record(s,now);
        return;
    }
    if (s->phase==LOCAL_WAIT_RELEASE && s->released && s->samples)
        s->phase=LOCAL_ACTIVE;
    if (s->phase==LOCAL_ACTIVE) {
        unsigned revision=s->edit_revision;
        unsigned position=s->edit_position;
        bool off=s->edit_off!=0;
        bool valid=s->edit_valid!=0;
        /* The ISR may preempt these reads. Retry next service if it published. */
        if (valid && revision==s->edit_revision && revision!=s->applied_revision) {
            unsigned level=p3_pot_output(position,off,s->minimum,s->maximum);
            if (level==P3_POT_LEVEL_UNKNOWN) { failed(s,P3_BAD_COMMAND,now); return; }
            s->requested=level;
            s->on_level=level;
            s->applied_revision=revision;
        }
    } else s->requested=0;
    unsigned desired=s->requested; /* Opening the switch never implies OFF. */
    if (desired>P3_LOCAL_LEVEL_MAX || (desired && (desired<s->minimum || desired>s->maximum))) {
        failed(s,P3_BAD_COMMAND,now); return;
    }
    s->output_matches=s->actual<255 ? ((desired>0)==(s->actual>0)) : 0x100u;
    bool change=s->sent==0x100u || desired!=s->sent || (!desired && s->actual<255u && s->actual!=0);
    if (change && (!desired || now-s->last_io_ms>=P3_LOCAL_UPDATE_MS)) {
        ++box->run_id;
        P3Result result=p3_send_output(port,box,s->address,desired);
        now=port.millis(port.context);
        if (result!=P3_OK) { failed(s,result,now); return; }
        /* A sent frame is not a gear acknowledgement. Invalidate old readback. */
        s->actual=s->gear_status=s->output_matches=0x100u;
        s->sent=desired; s->last_result=P3_OK; ++s->updates; s->last_io_ms=now;
        record(s,now);
    }
}
static bool poll_channel(volatile P3Local *s,P3Port port,volatile P3Mailbox *box) {
    if (!s || !box || !port.millis || !port.exchange || !port.wait_ms ||
        s->phase!=LOCAL_ACTIVE) return false;
    uint32_t now=port.millis(port.context);
    bool periodic=now-s->last_observed_ms>=P3_LOCAL_POLL_MS;
    bool settled=s->actual==0x100u && now-s->last_io_ms>=P3_LOCAL_VERIFY_IDLE_MS;
    if (!periodic && !settled) return false;
    ++box->run_id;
    P3Result result=p3_query_driver(port,box,s->address,false);
    now=port.millis(port.context);
    if (result!=P3_OK) { failed(s,result,now); return true; }
    observed(s); ++s->polls; s->last_observed_ms=now; s->last_result=P3_OK;
    if ((s->gear_status&LOCAL_GEAR_FAILURE) || (!s->requested && s->actual!=0))
        failed(s,P3_VERIFY_FAILED,now);
    else record(s,now);
    return true;
}
void p3_local_step(volatile P3Local *s,P3Port port,volatile P3Mailbox *box) {
    update_channel(s,port,box);
    (void)poll_channel(s,port,box);
}

void p3_local_service(volatile P3Local channels[P3_LOCAL_CHANNELS], P3Port port,
                      volatile P3Mailbox *box) {
    for (unsigned i=0; i<P3_LOCAL_CHANNELS; ++i)
        update_channel(&channels[i],port,box);
    /* Commands for both gears precede readback; at most one query pair per pass.
     * Periodic checks use last_observed_ms, so continuous edits cannot starve them. */
    for (unsigned i=0;i<P3_LOCAL_CHANNELS;++i)
        if (poll_channel(&channels[i],port,box)) break;
}
