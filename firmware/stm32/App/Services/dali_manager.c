#include "dali_manager.h"
#include <string.h>

bool shb_dali_manager_init(ShbDaliManager *m, const ShbSlaveConfig c[2], ShbGearProfile profile,
                           ShbDaliPort port) {
    memset(m, 0, sizeof(*m));
    if (!port.start || !port.poll || !profile.selected || !profile.lamp_on_mask ||
        !profile.fade_mask || !profile.fade_poll_ms ||
        (profile.lamp_on_mask & (profile.lamp_on_mask - 1u)) ||
        (profile.fade_mask & (profile.fade_mask - 1u)) ||
        (profile.lamp_on_mask & profile.fade_mask) ||
        ((profile.lamp_on_mask | profile.fade_mask) & profile.fault_mask))
        return false;
    for (unsigned i = 0; i < 2; ++i)
        if (c[i].enabled && c[i].short_address > 63)
            return false;
    if (c[0].enabled && c[1].enabled && c[0].short_address == c[1].short_address)
        return false;
    memcpy(m->config, c, sizeof(m->config));
    m->profile = profile;
    m->port = port;
    m->initializing = true;
    return true;
}
bool shb_dali_manager_ready(const ShbDaliManager *m) {
    return m->profile.selected && m->init_done_mask == 3 && !m->initializing;
}
static bool addressed(const ShbDaliManager *m, ShbActuation a) {
    return a.slave_id < 2 && m->config[a.slave_id].enabled &&
           a.short_address == m->config[a.slave_id].short_address;
}
bool shb_dali_manager_action(ShbDaliManager *m, ShbActuation a, uint32_t now) {
    return shb_dali_manager_ready(m) && addressed(m, a) && shb_pending_action(&m->pending, a, now);
}
bool shb_dali_manager_query(ShbDaliManager *m, ShbActuation a, uint32_t id, uint32_t now) {
    return shb_dali_manager_ready(m) && addressed(m, a) &&
           shb_pending_query(&m->pending, a, id, now);
}
static void finish(ShbDaliManager *m, ShbDaliReason reason, uint32_t now) {
    m->result.reason = reason;
    m->result.timestamp_ms = now;
    m->result.work = m->active;
    m->result.initialization = m->initializing;
    m->result_ready = true;
    m->stage = SHB_DM_IDLE;
    m->started = false;
    if (m->initializing) {
        uint8_t bit = (uint8_t)(1u << m->init_index);
        m->init_done_mask |= bit;
        if (reason != SHB_DALI_SUCCESS)
            m->init_failed_mask |= bit;
        ++m->init_index;
        if (m->init_index == 2)
            m->initializing = false;
    } else
        shb_pending_complete(&m->pending);
}
static bool obsolete(const ShbDaliManager *m) {
    uint8_t id = m->active.target.slave_id;
    return !m->initializing && m->active.kind == SHB_WORK_ACTUATE && m->pending.has_action[id] &&
           (m->pending.action[id].target.revision != m->active.target.revision ||
            m->pending.action[id].target.operation_id != m->active.target.operation_id);
}
void shb_dali_manager_poll(ShbDaliManager *m, uint32_t now) {
    if (!m->profile.selected || m->result_ready)
        return;
    if (m->stage == SHB_DM_IDLE) {
        memset(&m->result, 0, sizeof(m->result));
        m->wait_ms = 0;
        if (m->initializing) {
            m->active =
                (ShbDaliWork){SHB_WORK_ACTUATE,
                              {m->init_index, m->config[m->init_index].short_address, 0, 0, 0},
                              0,
                              now};
            m->initialization_started = true;
            if (!m->config[m->init_index].enabled) {
                finish(m, SHB_DALI_CONFIG, now);
                return;
            }
            m->stage = SHB_DM_ACTION;
        } else {
            ShbTake taken = shb_pending_take(&m->pending, now, &m->active);
            if (taken == SHB_NO_WORK)
                return;
            if (taken == SHB_WORK_EXPIRED) {
                finish(m, SHB_DALI_DEADLINE, now);
                return;
            }
            m->stage = m->active.kind == SHB_WORK_QUERY ? SHB_DM_STATUS : SHB_DM_ACTION;
        }
        m->attempts = 0;
    }
    /* A started physical transaction always finishes its receive window/guard.
     * The driver's bounded watchdog must release a failed transaction. */
    uint8_t answer = 0;
    if (m->started) {
        ShbBusPoll r = m->port.poll(m->port.context, now, &answer);
        if (r == SHB_BUS_BUSY)
            return;
        m->started = false;
        if (obsolete(m)) {
            finish(m, SHB_DALI_SUPERSEDED, now);
            return;
        }
        uint32_t limit = m->initializing ? 500 : m->active.kind == SHB_WORK_QUERY ? 4000 : 2000;
        if ((uint32_t)(now - m->active.admitted_ms) >= limit) {
            finish(m, SHB_DALI_DEADLINE, now);
            return;
        }
        if (r != SHB_BUS_DONE) {
            if (m->attempts < 2)
                return;
            /* A missing status must not suppress an independent level query. */
            if (!m->initializing && m->stage == SHB_DM_STATUS) {
                m->result.reason = r == SHB_BUS_SILENT ? SHB_DALI_NO_ANSWER : SHB_DALI_IO;
                m->stage = SHB_DM_LEVEL;
                m->attempts = 0;
            } else {
                finish(m, r == SHB_BUS_SILENT ? SHB_DALI_NO_ANSWER : SHB_DALI_IO, now);
                return;
            }
        } else if (m->stage == SHB_DM_ACTION) {
            if (m->initializing) {
                finish(m, SHB_DALI_SUCCESS, now);
                return;
            }
            m->stage = SHB_DM_STATUS;
            m->attempts = 0;
        } else if (m->stage == SHB_DM_STATUS) {
            m->result.status_valid = m->result.on_valid = true;
            m->result.status = answer;
            m->result.on = (answer & m->profile.lamp_on_mask) != 0;
            if (answer & m->profile.fade_mask) {
                m->wait_since_ms = now;
                m->wait_ms = m->profile.fade_poll_ms;
                m->attempts = 0;
                return;
            }
            m->stage = SHB_DM_LEVEL;
            m->attempts = 0;
        } else {
            m->result.level = answer;
            m->result.level_valid = answer != 255;
            bool valid = m->result.on_valid && m->result.level_valid;
            bool mismatch = !valid || (m->result.status & m->profile.fault_mask) != 0;
            if (m->active.kind == SHB_WORK_ACTUATE)
                mismatch |= answer != m->active.target.level ||
                            m->result.on != (m->active.target.level != 0);
            ShbDaliReason reason = !m->result.status_valid ? m->result.reason
                                   : mismatch              ? SHB_DALI_MISMATCH
                                                           : SHB_DALI_SUCCESS;
            finish(m, reason, now);
            return;
        }
    }
    uint32_t limit = m->initializing ? 500 : m->active.kind == SHB_WORK_QUERY ? 4000 : 2000;
    if ((uint32_t)(now - m->active.admitted_ms) >= limit) {
        finish(m, SHB_DALI_DEADLINE, now);
        return;
    }
    if (obsolete(m)) {
        finish(m, SHB_DALI_SUPERSEDED, now);
        return;
    }
    if (m->wait_ms && (uint32_t)(now - m->wait_since_ms) < m->wait_ms)
        return;
    m->wait_ms = 0;
    ShbDaliCommand command = m->stage == SHB_DM_STATUS     ? SHB_DALI_STATUS
                             : m->stage == SHB_DM_LEVEL    ? SHB_DALI_ACTUAL_LEVEL
                             : m->active.target.level == 0 ? SHB_DALI_OFF
                                                           : SHB_DALI_LEVEL;
    uint8_t frame[2];
    if (!shb_dali_frame(m->active.target.short_address, command, m->active.target.level, frame)) {
        finish(m, SHB_DALI_CONFIG, now);
        return;
    }
    if (m->port.start(m->port.context, frame, m->stage != SHB_DM_ACTION, now)) {
        m->started = true;
        ++m->attempts;
    }
}
bool shb_dali_manager_result(ShbDaliManager *m, ShbDaliResult *out) {
    if (!out || !m->result_ready)
        return false;
    *out = m->result;
    m->result_ready = false;
    return true;
}
