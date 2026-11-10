#include "dali_pending.h"
bool shb_pending_action(ShbDaliPending *p, ShbActuation t, uint32_t now) {
    if (t.slave_id >= SHB_SLAVES || t.short_address > 63 || t.level == 255)
        return false;
    uint8_t i = t.slave_id;
    if (p->has_action[i])
        now = p->action[i].admitted_ms;
    p->action[i] = (ShbDaliWork){SHB_WORK_ACTUATE, t, 0, now};
    p->has_action[i] = true;
    return true;
}
bool shb_pending_query(ShbDaliPending *p, ShbActuation t, uint32_t id, uint32_t now) {
    if (t.slave_id >= SHB_SLAVES || t.short_address > 63 || p->has_query[t.slave_id])
        return false;
    p->query[t.slave_id] = (ShbDaliWork){SHB_WORK_QUERY, t, id, now};
    p->has_query[t.slave_id] = true;
    return true;
}
ShbTake shb_pending_take(ShbDaliPending *p, uint32_t now, ShbDaliWork *out) {
    if (p->busy || !out)
        return SHB_NO_WORK;
    /* Expirations are examined globally, including action work behind queries. */
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (unsigned offset = 0; offset < SHB_SLAVES; ++offset) {
            uint8_t i = (uint8_t)((p->next_slave + offset) % SHB_SLAVES);
            bool *present = pass == 0 ? &p->has_query[i] : &p->has_action[i];
            ShbDaliWork *w = pass == 0 ? &p->query[i] : &p->action[i];
            uint32_t budget = pass == 0 ? 4000 : 2000;
            if (*present && (uint32_t)(now - w->admitted_ms) >= budget) {
                *out = *w;
                *present = false;
                return SHB_WORK_EXPIRED;
            }
        }
    }
    for (unsigned offset = 0; offset < SHB_SLAVES; ++offset) {
        uint8_t i = (uint8_t)((p->next_slave + offset) % SHB_SLAVES);
        bool *present = p->has_query[i] ? &p->has_query[i] : &p->has_action[i];
        if (!*present)
            continue;
        *out = p->has_query[i] ? p->query[i] : p->action[i];
        *present = false;
        p->busy = true;
        p->next_slave = (uint8_t)((i + 1) % SHB_SLAVES);
        return SHB_WORK_AVAILABLE;
    }
    return SHB_NO_WORK;
}
void shb_pending_complete(ShbDaliPending *p) {
    p->busy = false;
}
