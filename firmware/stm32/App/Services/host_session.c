#include "host_session.h"
#include <string.h>
void shb_host_fault(ShbHostSession *s) {
    s->state = SHB_HOST_RECOVERING;
    s->query_pending = false;
    memset(&s->snapshot, 0, sizeof(s->snapshot));
}
void shb_host_close(ShbHostSession *s) {
    shb_host_fault(s);
    s->state = SHB_HOST_OFFLINE;
}
bool shb_host_begin(ShbHostSession *s, uint32_t now, uint32_t timeout) {
    shb_host_fault(s);
    if (timeout == 0 || timeout >= 0x80000000u || s->context == UINT32_MAX)
        return false;
    ++s->context;
    s->started_ms = now;
    s->timeout_ms = timeout;
    s->state = SHB_HOST_SYNCHRONIZING;
    return true;
}
void shb_host_poll(ShbHostSession *s, uint32_t now) {
    if ((s->state == SHB_HOST_SYNCHRONIZING || s->state == SHB_HOST_WAIT_READY) &&
        (uint32_t)(now - s->started_ms) >= s->timeout_ms)
        shb_host_fault(s);
}
bool shb_host_next_query(ShbHostSession *s, uint32_t now, ShbStatusQuery *query) {
    shb_host_poll(s, now);
    if (!query || (s->state != SHB_HOST_SYNCHRONIZING && s->state != SHB_HOST_WAIT_READY) ||
        s->correlation == UINT32_MAX)
        return false;
    ++s->correlation;
    s->query_pending = true;
    s->state = SHB_HOST_WAIT_READY;
    *query = (ShbStatusQuery){s->context, s->correlation};
    return true;
}
bool shb_host_status(ShbHostSession *s, ShbStatusQuery query, ShbStatusSnapshot snapshot,
                     uint32_t now) {
    shb_host_poll(s, now);
    if (s->state != SHB_HOST_WAIT_READY || !s->query_pending || query.context != s->context ||
        query.correlation != s->correlation || snapshot.init_done_mask > 3 ||
        snapshot.init_failed_mask > 3 || snapshot.config_valid_mask > 3 ||
        (snapshot.init_failed_mask & ~snapshot.init_done_mask) ||
        (snapshot.ready && snapshot.init_done_mask != 3))
        return false;
    s->query_pending = false;
    s->snapshot = snapshot;
    if (snapshot.ready && snapshot.config_valid_mask == 3) {
        s->state = SHB_HOST_ACTIVE;
        return true;
    }
    return false;
}
bool shb_host_accepts(const ShbHostSession *s, bool ready) {
    return ready && s->state == SHB_HOST_ACTIVE;
}
