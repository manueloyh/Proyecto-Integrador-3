#include "dali_manager.h"
#include "dali_rx.h"
#include "knx_feedback.h"
#include "knx_tx.h"
#include "host_session.h"
#include "dali_timing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        ++checks;                                                                                  \
        if (!(x)) {                                                                                \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                                \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)
typedef struct {
    bool busy, response;
    uint32_t started;
    uint8_t frame[2], level[2];
    bool absent[2], fail_transmit[2], silent_status, fading, stalled, lamp_fault;
    unsigned transmissions[2];
} FakeBus;
static unsigned slave(uint8_t address) {
    return (address >> 1) == 7 ? 0 : 1;
}
static bool start(void *context, const uint8_t frame[2], bool response, uint32_t now) {
    FakeBus *b = context;
    CHECK(!b->busy);
    if (b->stalled)
        return false;
    b->busy = true;
    b->response = response;
    b->started = now;
    memcpy(b->frame, frame, 2);
    ++b->transmissions[slave(frame[0])];
    return true;
}
static ShbBusPoll poll_bus(void *context, uint32_t now, uint8_t *answer) {
    FakeBus *b = context;
    CHECK(b->busy);
    if ((uint32_t)(now - b->started) < 2)
        return SHB_BUS_BUSY;
    b->busy = false;
    unsigned i = slave(b->frame[0]);
    if (b->fail_transmit[i])
        return SHB_BUS_ERROR;
    if (!b->response) {
        if (!b->absent[i])
            b->level[i] = (b->frame[0] & 1) ? 0 : b->frame[1];
        return SHB_BUS_DONE;
    }
    if (b->absent[i] || (b->silent_status && b->frame[1] == 0x90))
        return SHB_BUS_SILENT;
    *answer =
        b->frame[1] == 0xa0
            ? b->level[i]
            : (uint8_t)((b->level[i] ? 4 : 0) | (b->fading ? 16 : 0) | (b->lamp_fault ? 2 : 0));
    return SHB_BUS_DONE;
}
static const ShbSlaveConfig cfg[2] = {{true, 7, {{170, 220, 254}}}, {true, 23, {{170, 220, 254}}}};
static const ShbGearProfile gear = {true, 4, 16, 2,
                                    10}; /* Synthetic profile, not selected for hardware. */
static ShbDaliResult next_result(ShbDaliManager *m, uint32_t *now) {
    ShbDaliResult result;
    for (unsigned n = 0; n < 4500; ++n) {
        shb_dali_manager_poll(m, (*now)++);
        if (shb_dali_manager_result(m, &result))
            return result;
    }
    CHECK(false);
    return (ShbDaliResult){0};
}
static void initialize(ShbDaliManager *m, FakeBus *bus, uint32_t *now) {
    ShbDaliPort port = {bus, start, poll_bus};
    CHECK(shb_dali_manager_init(m, cfg, gear, port));
    ShbDaliResult r = next_result(m, now);
    CHECK(r.initialization && r.work.target.slave_id == 0);
    r = next_result(m, now);
    CHECK(r.initialization && r.work.target.slave_id == 1);
    CHECK(shb_dali_manager_ready(m) && m->init_done_mask == 3);
}
static void manager_cases(void) {
    FakeBus bus = {0};
    ShbDaliManager m;
    uint32_t now = UINT32_MAX - 10;
    initialize(&m, &bus, &now);
    CHECK(m.init_failed_mask == 0);
    ShbActuation a = {0, 7, 220, 1, 1}, b = {1, 23, 254, 1, 1};
    CHECK(shb_dali_manager_action(&m, a, now));
    CHECK(shb_dali_manager_action(&m, b, now));
    ShbDaliResult r = next_result(&m, &now);
    CHECK(r.reason == SHB_DALI_SUCCESS && r.on && r.level == 220 && r.work.target.slave_id == 0);
    r = next_result(&m, &now);
    CHECK(r.reason == SHB_DALI_SUCCESS && r.level == 254 && r.work.target.slave_id == 1);
    bus.absent[0] = true;
    ++a.revision;
    ++a.operation_id;
    a.level = 170;
    CHECK(shb_dali_manager_action(&m, a, now));
    CHECK(shb_dali_manager_query(&m, b, 42, now));
    r = next_result(&m, &now);
    CHECK(r.work.target.slave_id == 0 && !r.on_valid && !r.level_valid &&
          r.reason != SHB_DALI_SUCCESS);
    r = next_result(&m, &now);
    CHECK(r.work.kind == SHB_WORK_QUERY && r.work.query_id == 42 && r.reason == SHB_DALI_SUCCESS);
    bus.absent[0] = false;
    bus.silent_status = true;
    CHECK(shb_dali_manager_query(&m, a, 43, now));
    r = next_result(&m, &now);
    CHECK(!r.on_valid && r.level_valid && r.reason != SHB_DALI_SUCCESS);
    bus.silent_status = false;
    CHECK(shb_dali_manager_action(&m, a, now));
    shb_dali_manager_poll(&m, now++);
    ++a.revision;
    ++a.operation_id;
    a.level = 254;
    CHECK(shb_dali_manager_action(&m, a, now));
    r = next_result(&m, &now);
    CHECK(r.reason == SHB_DALI_SUPERSEDED);
    r = next_result(&m, &now);
    CHECK(r.reason == SHB_DALI_SUCCESS && r.level == 254);
    bus.lamp_fault = true;
    CHECK(shb_dali_manager_query(&m, a, 45, now));
    r = next_result(&m, &now);
    CHECK(r.reason == SHB_DALI_MISMATCH && r.on_valid && r.level_valid);
    bus.lamp_fault = false;
    bus.fading = true;
    CHECK(shb_dali_manager_query(&m, a, 44, now));
    r = next_result(&m, &now);
    CHECK(r.reason == SHB_DALI_DEADLINE);
    bus.fading = false;
    FakeBus broken = {0};
    broken.fail_transmit[0] = true;
    now = 0;
    initialize(&m, &broken, &now);
    CHECK(m.init_failed_mask == 1 && broken.transmissions[0] == 2 && broken.transmissions[1] == 1);
    ShbGearProfile invalid = gear;
    invalid.selected = false;
    CHECK(!shb_dali_manager_init(&m, cfg, invalid, (ShbDaliPort){&bus, start, poll_bus}));
    FakeBus stalled = {0};
    stalled.stalled = true;
    now = 0;
    initialize(&m, &stalled, &now);
    CHECK(m.init_failed_mask == 3 && now <= 1002);
}
static void receiver_cases(void) {
    for (unsigned value = 0; value < 256; ++value) {
        ShbDaliRx rx;
        CHECK(shb_dali_rx_init(&rx, (ShbRxTiming){350, 480, 1920}));
        uint8_t halves[22] = {0, 1};
        for (unsigned bit = 0; bit < 8; ++bit) {
            halves[2 + 2 * bit] = (uint8_t)!((value >> (7 - bit)) & 1);
            halves[3 + 2 * bit] = (uint8_t)((value >> (7 - bit)) & 1);
        }
        for (unsigned i = 18; i < 22; ++i)
            halves[i] = 1;
        bool before = true;
        for (unsigned i = 0; i < 22; ++i) {
            if ((halves[i] != 0) != before)
                shb_dali_rx_edge(&rx, (uint16_t)(65000u + (i * 1250u + 1) / 3), halves[i] != 0);
            before = halves[i] != 0;
        }
        uint8_t answer = 0;
        CHECK(shb_dali_rx_finish(&rx, (uint16_t)(65000u + 11000u), &answer) && answer == value);
        CHECK(!shb_dali_rx_finish(&rx, (uint16_t)(65000u + 11001u), &answer));
    }
    ShbDaliRx rx;
    uint8_t out;
    CHECK(shb_dali_rx_init(&rx, (ShbRxTiming){350, 480, 1920}));
    shb_dali_rx_edge(&rx, 0, false);
    shb_dali_rx_edge(&rx, 20, true);
    CHECK(rx.invalid && !shb_dali_rx_finish(&rx, 2000, &out));
    CHECK(!shb_dali_rx_init(&rx, (ShbRxTiming){0, 480, 1920}));
}
static void feedback_and_tx(void) {
    ShbKnxMapping map = {0};
    map.source = 0x10ff;
    for (unsigned i = 0; i < 2; ++i) {
        map.channel[i].enabled = true;
        for (unsigned j = 0; j < SHB_OBJECTS; ++j)
            map.channel[i].ga[j] = (uint16_t)(1 + 16 * i + j);
    }
    ShbSlaveState state = {0};
    state.on_valid = state.level_valid = true;
    state.observed_on = true;
    state.observed_level = 220;
    ShbFeedback f;
    CHECK(shb_feedback_build(&map, &cfg[0], &state, 0, false, false, SHB_STATE_ONOFF, &f));
    CHECK(f.count == 5 && f.group[0].destination == map.channel[0].ga[SHB_ONOFF_VALID]);
    CHECK(f.scaling[4] && f.group[4].value == 153);
    CHECK(shb_feedback_build_mask(&map, &cfg[0], &state, 0, false, 0x0c, &f));
    CHECK(f.count == 5 && f.group[3].operation == SHB_GROUP_RESPONSE &&
          f.group[4].operation == SHB_GROUP_RESPONSE);
    CHECK(shb_feedback_build(&map, &cfg[0], &state, 0, false, true, SHB_STATE_BRIGHTNESS, &f));
    CHECK(f.count == 4 && f.group[3].operation == SHB_GROUP_RESPONSE);
    state.level_valid = false;
    CHECK(shb_feedback_build(&map, &cfg[0], &state, 0, true, true, SHB_STATE_BRIGHTNESS, &f));
    CHECK(f.count == 3 && f.group[1].value == 0 && f.group[2].value == 1);
    ShbKnxTx tx = {0};
    tx.next_seq = 255;
    ShbKvtFrame frame, confirm = {3, 255, 1, {0}};
    CHECK(shb_knx_tx_begin(&tx, &f.group[0], false, UINT32_MAX - 10, &frame) && frame.seq == 255);
    CHECK(!shb_knx_tx_begin(&tx, &f.group[0], false, 1, &frame));
    confirm.seq = 254;
    CHECK(shb_knx_tx_confirm(&tx, &confirm) == SHB_TX_IGNORED);
    confirm.seq = 255;
    CHECK(shb_knx_tx_confirm(&tx, &confirm) == SHB_TX_POSITIVE);
    CHECK(shb_knx_tx_confirm(&tx, &confirm) == SHB_TX_IGNORED);
    CHECK(shb_knx_tx_begin(&tx, &f.group[0], false, UINT32_MAX - 10, &frame) && frame.seq == 0);
    CHECK(shb_knx_tx_poll(&tx, 7989) == SHB_TX_TIMEOUT && tx.state == SHB_TX_RECOVER);
    CHECK(!shb_knx_tx_begin(&tx, &f.group[0], false, 8000, &frame));
    shb_knx_tx_new_session(&tx);
    CHECK(shb_knx_tx_begin(&tx, &f.group[0], false, 8001, &frame));
    confirm.seq = frame.seq;
    confirm.payload[0] = 1;
    CHECK(shb_knx_tx_confirm(&tx, &confirm) == SHB_TX_NEGATIVE && tx.state == SHB_TX_IDLE);
}
static void sessions_and_timing(void) {
    ShbHostSession s = {0};
    ShbStatusQuery q, old;
    ShbStatusSnapshot ready = {true, 3, 1, 3, 0};
    CHECK(shb_host_begin(&s, UINT32_MAX - 10, 100));
    CHECK(shb_host_next_query(&s, 0, &q));
    old = q;
    ready.config_valid_mask = 1;
    CHECK(!shb_host_status(&s, q, ready, 1) && !shb_host_accepts(&s, true));
    CHECK(shb_host_next_query(&s, 2, &q));
    CHECK(!shb_host_status(&s, old, ready, 2));
    ready.config_valid_mask = 3;
    CHECK(shb_host_status(&s, q, ready, 3) && shb_host_accepts(&s, true)); /* degraded READY */
    shb_host_close(&s);
    CHECK(!shb_host_accepts(&s, true));
    CHECK(shb_host_begin(&s, 0, 100));
    CHECK(shb_host_next_query(&s, 90, &q));
    shb_host_poll(&s, 100);
    CHECK(s.state == SHB_HOST_RECOVERING);
    CHECK(!shb_host_status(&s, q, ready, 100)); /* polling/query did not renew deadline */
    ShbPhysicalTiming t = {true, {350, 480, 1920}, 15834, 3000, 12000, 25000, 3000, 3000, 3000};
    CHECK(shb_dali_timing_valid(&t));
    t.reply_end_us = 15000;
    CHECK(!shb_dali_timing_valid(&t));
    t.reply_end_us = 25000;
    t.selected = false;
    CHECK(!shb_dali_timing_valid(&t));
}
int main(void) {
    manager_cases();
    receiver_cases();
    feedback_and_tx();
    sessions_and_timing();
    printf("OK services: %u checks; injected driver only.\n", checks);
    return 0;
}
