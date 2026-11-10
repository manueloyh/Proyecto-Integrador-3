#include "brightness.h"
#include "inputs.h"
#include "gateway.h"
#include "dali_protocol.h"
#include "dali_pending.h"
#include "knx_protocol.h"
#include "knx_mapping.h"
#include "host_session.h"
#include "host_ingress.h"
#include "kvt.h"
#include "vectors.h"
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
static ShbSlaveConfig config[2] = {
    {true, 7, {{170, 220, 254}}},
    {true, 23, {{170, 220, 254}}}}; /* Synthetic addresses for tests only, never board defaults. */
static void brightness(void) {
    ShbBrightness c = {{170, 220, 254}};
    uint8_t p = 99;
    CHECK(shb_brightness_valid(&c));
    for (unsigned n = 0; n <= 100; ++n)
        CHECK(shb_band((uint8_t)n) == (n <= 20 ? SHB_LOW : n <= 60 ? SHB_MED : SHB_HIGH));
    CHECK(shb_dpt_to_percent(0) == 0);
    CHECK(shb_dpt_to_percent(1) == 0);
    CHECK(shb_dpt_to_percent(2) == 1);
    CHECK(shb_dpt_to_percent(255) == 100);
    CHECK(shb_percent_to_dpt(100) == 255);
    CHECK(shb_observed_percent(&c, 0, &p) && p == 0);
    CHECK(shb_observed_percent(&c, 170, &p) && p == 20);
    CHECK(shb_observed_percent(&c, 220, &p) && p == 60);
    CHECK(shb_observed_percent(&c, 254, &p) && p == 100);
    CHECK(!shb_observed_percent(&c, 255, &p));
    CHECK(!shb_observed_percent(&c, 219, &p));
}
static void inputs(void) {
    for (unsigned initial = 0; initial < 2; ++initial) {
        ShbSwitch s = {0};
        for (unsigned n = 0; n < 3; ++n)
            CHECK(!shb_switch_sample(&s, initial != 0));
        CHECK(s.initialized);
        CHECK(!shb_switch_sample(&s, initial == 0));
        CHECK(!shb_switch_sample(&s, initial != 0)); /* bounce */
        CHECK(!shb_switch_sample(&s, initial == 0));
        CHECK(!shb_switch_sample(&s, initial == 0));
        CHECK(shb_switch_sample(&s, initial == 0));
        CHECK(!shb_switch_sample(&s, initial == 0));
    }
    ShbAnalog a;
    CHECK(!shb_analog_init(&a, (ShbAdcCalibration){100, 100, false}));
    CHECK(!shb_analog_sample(&a, 0));
    CHECK(shb_analog_init(&a, (ShbAdcCalibration){100, 1100, false}));
    for (unsigned n = 0; n < 3; ++n)
        CHECK(!shb_analog_sample(&a, 300));
    CHECK(shb_analog_sample(&a, 300) && a.percent == 20 && a.band == SHB_LOW);
    CHECK(shb_analog_sample(&a, 340) && a.percent == 21 && a.band == SHB_LOW);
    CHECK(shb_analog_sample(&a, 340) && a.band == SHB_MED);
    CHECK(!shb_analog_sample(&a, 4096));
    CHECK(shb_analog_init(&a, (ShbAdcCalibration){100, 1100, true}));
    for (unsigned n = 0; n < 4; ++n)
        (void)shb_analog_sample(&a, 0);
    CHECK(a.percent == 100 && a.initialized);
}
static void gateway(void) {
    ShbGateway g;
    CHECK(shb_gateway_init(&g, config, 40));
    CHECK(!shb_gateway_toggle(&g, 0));
    CHECK(!shb_gateway_brightness(&g, 0, 70));
    g.ready = true;
    CHECK(shb_gateway_brightness(&g, 0, 35));
    CHECK(g.slave[0].revision == 0);
    CHECK(shb_gateway_onoff(&g, 0, true));
    CHECK(g.slave[0].target_level == 220);
    ShbActuation old, current;
    CHECK(shb_gateway_target(&g, 0, &old));
    CHECK(shb_gateway_brightness(&g, 0, 50));
    CHECK(g.slave[0].revision == old.revision);
    CHECK(shb_gateway_result(&g, &old, true, true, true, 220, 10));
    CHECK(g.slave[0].operation == SHB_VERIFIED);
    CHECK(!shb_gateway_result(&g, &old, true, false, true, 0, 11)); /* duplicate completion */
    CHECK(shb_gateway_toggle(&g, 0));
    CHECK(!g.slave[0].desired_on);
    CHECK(!shb_gateway_result(&g, &old, true, true, true, 220, 11));
    CHECK(!g.slave[0].on_valid);
    CHECK(shb_gateway_brightness(&g, 0, 90));
    CHECK(g.slave[0].target_level == 0);
    CHECK(shb_gateway_toggle(&g, 0));
    CHECK(g.slave[0].target_level == 254);
    CHECK(shb_gateway_pot(&g, 41, SHB_MED)); /* takeover <3 */
    CHECK(g.slave[0].source == SHB_PHYSICAL && g.slave[1].desired_percent == 41);
    CHECK(shb_gateway_pot(&g, 42, SHB_MED));
    CHECK(g.slave[0].desired_percent == 41);
    CHECK(shb_gateway_pot(&g, 43, SHB_MED));
    CHECK(g.slave[0].desired_percent == 41);
    CHECK(shb_gateway_pot(&g, 44, SHB_MED));
    CHECK(g.slave[0].desired_percent == 44);
    CHECK(!shb_gateway_brightness(&g, 0, 0));
    CHECK(!shb_gateway_toggle(&g, 2));
    CHECK(shb_gateway_target(&g, 0, &current));
    CHECK(shb_gateway_result(&g, &current, true, false, true, 0, 12));
    CHECK(g.slave[0].operation == SHB_FAILED && g.slave[0].on_valid && !g.slave[0].observed_on);
    CHECK(shb_gateway_brightness(&g, 0, 90));
    CHECK(shb_gateway_target(&g, 0, &current));
    CHECK(shb_gateway_result(&g, &current, true, true, true, 255, 13));
    CHECK(!g.slave[0].level_valid);
    g.slave[0].revision = UINT32_MAX;
    CHECK(shb_gateway_toggle(&g, 0));
    CHECK(g.slave[0].revision == 0);
    ShbSlaveConfig bad[2] = {config[0], config[0]};
    CHECK(!shb_gateway_init(&g, bad, 50));
    bad[1] = config[1];
    bad[0].short_address = SHB_UNCONFIGURED;
    CHECK(!shb_gateway_init(&g, bad, 50));
    CHECK(!g.ready);
}
static void pending(void) {
    ShbDaliPending p = {0};
    ShbDaliWork out;
    ShbActuation a = {0, 7, 170, 1, 1}, b = {1, 23, 254, 1, 1};
    CHECK(shb_pending_action(&p, a, 0));
    CHECK(shb_pending_action(&p, b, 0));
    CHECK(shb_pending_take(&p, 1, &out) == SHB_WORK_AVAILABLE && out.target.slave_id == 0);
    CHECK(shb_pending_take(&p, 1, &out) == SHB_NO_WORK);
    ++a.revision;
    CHECK(shb_pending_action(&p, a, 1));
    shb_pending_complete(&p);
    CHECK(shb_pending_take(&p, 2, &out) == SHB_WORK_AVAILABLE && out.target.slave_id == 1);
    shb_pending_complete(&p);
    CHECK(shb_pending_query(&p, a, 42, 2));
    CHECK(!shb_pending_query(&p, a, 43, 3));
    CHECK(shb_pending_take(&p, 3, &out) == SHB_WORK_AVAILABLE && out.kind == SHB_WORK_QUERY &&
          out.query_id == 42);
    shb_pending_complete(&p);
    CHECK(shb_pending_take(&p, 2001, &out) == SHB_WORK_EXPIRED);
    CHECK(shb_pending_query(&p, a, 44, UINT32_MAX - 100));
    CHECK(shb_pending_take(&p, 3900, &out) == SHB_WORK_EXPIRED);
    CHECK(shb_pending_take(&p, 3900, &out) == SHB_NO_WORK);
}
static unsigned received;
static ShbKvtFrame last;
static void receive(void *ctx, const ShbKvtFrame *f) {
    (void)ctx;
    ++received;
    last = *f;
}
static void protocols(void) {
    uint8_t wire[41], halves[38], frame[2];
    for (unsigned i = 0; i < VECTOR_COUNT; ++i) {
        const TestVector *v = &vectors[i];
        for (size_t split = 0; split <= v->length; ++split) {
            ShbKvtParser p = {0};
            received = 0;
            shb_kvt_feed(&p, v->bytes, split, 0, receive, NULL);
            shb_kvt_feed(&p, v->bytes + split, v->length - split, 1, receive, NULL);
            CHECK(received == 1);
            CHECK(shb_kvt_encode(&last, wire) == v->length);
            CHECK(memcmp(wire, v->bytes, v->length) == 0);
        }
        if (v->bytes[3] != 3) {
            ShbKnxGroup g;
            CHECK(shb_knx_decode(last.payload, last.length, &g));
            CHECK(shb_knx_encode(&g, false, wire) == last.length);
            CHECK(memcmp(wire, last.payload, last.length) == 0);
        }
    }
    ShbKvtFrame f = {1, 255, 3, {0xa5, 0x5a, 0x01}};
    size_t n = shb_kvt_encode(&f, wire);
    ShbKvtParser p = {0};
    received = 0;
    shb_kvt_feed(&p, wire, n, 0, receive, NULL);
    shb_kvt_feed(&p, wire, n, 0, receive, NULL);
    CHECK(received == 2 && last.seq == 255);
    wire[n - 1] ^= 1;
    shb_kvt_feed(&p, wire, n, 1, receive, NULL);
    CHECK(received == 2 && p.invalid > 0);
    wire[n - 1] ^= 1;
    shb_kvt_feed(&p, wire, n, 2, receive, NULL);
    CHECK(received == 3);
    shb_kvt_feed(&p, wire, 5, UINT32_MAX - 50, receive, NULL);
    shb_kvt_poll(&p, 49, receive, NULL);
    CHECK(p.timeouts == 1);
    shb_kvt_feed(&p, wire, n, 50, receive, NULL);
    CHECK(received == 4);
    shb_kvt_feed(&p, wire, 4, 51, receive, NULL);
    shb_kvt_reset(&p);
    CHECK(p.used == 0);
    CHECK(shb_dali_frame(63, SHB_DALI_LEVEL, 254, frame) && frame[0] == 126 && frame[1] == 254);
    shb_dali_halves(frame, halves);
    CHECK(halves[0] == 0 && halves[1] == 1);
    for (unsigned i = 0; i < 16; ++i) {
        CHECK(halves[2 + 2 * i] != halves[3 + 2 * i]);
        CHECK(halves[3 + 2 * i] == ((frame[i / 8] >> (7 - i % 8)) & 1));
    }
    for (unsigned i = 34; i < 38; ++i)
        CHECK(halves[i] == 1);
    CHECK(!shb_dali_frame(64, SHB_DALI_OFF, 0, frame));
    CHECK(!shb_dali_frame(7, SHB_DALI_LEVEL, 255, frame));
    CHECK(shb_dali_frame(7, SHB_DALI_STATUS, 0, frame) && frame[0] == 15 && frame[1] == 0x90);
    ShbKnxGroup group = {0x10ff, 3, SHB_GROUP_RESPONSE, 8, 153}, parsed;
    CHECK(shb_knx_encode(&group, true, wire) == 10);
    CHECK(shb_knx_decode(wire, 10, &parsed) && parsed.value == 153 &&
          parsed.operation == SHB_GROUP_RESPONSE);
    wire[9] ^= 1;
    CHECK(!shb_knx_decode(wire, 10, &parsed));
    wire[6] = 0x40;
    CHECK(!shb_knx_decode(wire, 10, &parsed));
    /* Long garbage stream, bounded parser, then recover a known complete frame. */
    uint32_t random = 19;
    shb_kvt_reset(&p);
    received = 0;
    for (unsigned i = 0; i < 50000; ++i) {
        random = random * 1664525u + 1013904223u;
        uint8_t byte = (uint8_t)(random >> 24);
        shb_kvt_feed(&p, &byte, 1, i, receive, NULL);
        CHECK(p.used < SHB_KVT_FRAME);
    }
    shb_kvt_poll(&p, 50200, receive, NULL);
    received = 0;
    shb_kvt_feed(&p, vectors[0].bytes, vectors[0].length, 50201, receive, NULL);
    CHECK(received == 1);
}
static void mapping_and_session(void) {
    ShbKnxMapping m = {0};
    m.source = 0x10ff;
    for (unsigned i = 0; i < 2; ++i) {
        m.channel[i].enabled = true;
        for (unsigned j = 0; j < SHB_OBJECTS; ++j)
            m.channel[i].ga[j] = (uint16_t)(1 + 16 * i + j);
    }
    CHECK(shb_knx_mapping_valid(&m));
    ShbKnxEvent e;
    ShbKnxGroup k = {0x1001, m.channel[0].ga[SHB_CMD_BRIGHTNESS], SHB_GROUP_WRITE, 8, 1};
    CHECK(!shb_knx_map(&m, &k, &e));
    k.value = 2;
    CHECK(shb_knx_map(&m, &k, &e) && e.value == 1 && !e.read && e.slave_id == 0);
    k.size = 1;
    CHECK(!shb_knx_map(&m, &k, &e));
    k.destination = m.channel[1].ga[SHB_STATE_ONOFF];
    k.operation = SHB_GROUP_READ;
    k.size = 0;
    CHECK(shb_knx_map(&m, &k, &e) && e.read && e.slave_id == 1);
    k.operation = SHB_GROUP_WRITE;
    CHECK(!shb_knx_map(&m, &k, &e));
    m.channel[1].ga[0] = m.channel[0].ga[1];
    CHECK(!shb_knx_mapping_valid(&m));
    m.channel[1].ga[0] = SHB_GA_UNCONFIGURED;
    CHECK(!shb_knx_mapping_valid(&m));
    ShbHostSession s = {0};
    CHECK(!shb_host_accepts(&s, true));
    ShbStatusQuery query, stale;
    ShbStatusSnapshot snapshot = {false, 0, 0, 3, 0};
    CHECK(shb_host_begin(&s, 0, 100));
    CHECK(shb_host_next_query(&s, 0, &query));
    stale = query;
    --stale.correlation;
    CHECK(!shb_host_status(&s, stale, snapshot, 0));
    CHECK(!shb_host_status(&s, query, snapshot, 1));
    CHECK(!shb_host_accepts(&s, true));
    snapshot.ready = true;
    snapshot.init_done_mask = 3;
    CHECK(!shb_host_status(&s, query, snapshot, 2));
    CHECK(shb_host_next_query(&s, 2, &query));
    CHECK(shb_host_status(&s, query, snapshot, 2));
    CHECK(shb_host_accepts(&s, true));
    CHECK(!shb_host_accepts(&s, false));
    shb_host_fault(&s);
    CHECK(!shb_host_accepts(&s, true));
    CHECK(!shb_host_status(&s, query, snapshot, 3));
    stale = query;
    CHECK(shb_host_begin(&s, 3, 100));
    CHECK(shb_host_next_query(&s, 3, &query));
    CHECK(!shb_host_status(&s, stale, snapshot, 3));
    m.channel[1].ga[0] = 17;
    ShbKvtFrame f = {1, 0, 9, {0}};
    k = (ShbKnxGroup){0x1001, m.channel[0].ga[0], SHB_GROUP_WRITE, 1, 1};
    uint8_t tp[10];
    (void)shb_knx_encode(&k, false, tp);
    memcpy(f.payload, tp, 9);
    CHECK(shb_host_command(&s, true, &m, &f, &e) == SHB_INGRESS_NOT_READY);
    CHECK(shb_host_status(&s, query, snapshot, 4));
    CHECK(shb_host_command(&s, false, &m, &f, &e) == SHB_INGRESS_NOT_READY);
    CHECK(shb_host_command(&s, true, &m, &f, &e) == SHB_INGRESS_OK && e.value == 1);
    f.type = 4;
    CHECK(shb_host_command(&s, true, &m, &f, &e) == SHB_INGRESS_TYPE);
    f.type = 5;
    CHECK(shb_host_command(&s, true, &m, &f, &e) == SHB_INGRESS_TYPE);
    f.type = 1;
    f.payload[8] ^= 1;
    CHECK(shb_host_command(&s, true, &m, &f, &e) == SHB_INGRESS_TP);
}
static void software_chain(void) {
    /* Native end-to-end scenario through real C layers; observation is injected,
     * not a simulated claim that the physical driver or lamp worked. */
    ShbGateway g;
    CHECK(shb_gateway_init(&g, config, 50));
    g.ready = true;
    for (uint8_t id = 0; id < 2; ++id) {
        ShbKnxGroup command = {0x1001, (uint16_t)(2 + id), SHB_GROUP_WRITE, 1, 1}, decoded;
        uint8_t tp[10], bytes[41], dali[2];
        size_t n = shb_knx_encode(&command, false, tp);
        ShbKvtFrame f = {1, id, 0, {0}};
        f.length = (uint8_t)n;
        memcpy(f.payload, tp, n);
        n = shb_kvt_encode(&f, bytes);
        ShbKvtParser parser = {0};
        received = 0;
        for (size_t i = 0; i < n; ++i)
            shb_kvt_feed(&parser, bytes + i, 1, (uint32_t)i, receive, NULL);
        CHECK(received == 1 && shb_knx_decode(last.payload, last.length, &decoded));
        CHECK(decoded.value == 1 && shb_gateway_onoff(&g, id, decoded.value != 0));
        ShbActuation action;
        CHECK(shb_gateway_target(&g, id, &action));
        CHECK(shb_dali_frame(action.short_address, SHB_DALI_LEVEL, action.level, dali));
        CHECK(dali[0] == (uint8_t)(config[id].short_address << 1) && dali[1] == 220);
        CHECK(shb_gateway_result(&g, &action, true, true, true, 220, 100));
        CHECK(g.slave[id].operation == SHB_VERIFIED);
        uint8_t pct;
        CHECK(shb_observed_percent(&config[id].brightness, g.slave[id].observed_level, &pct) &&
              pct == 60);
        ShbKnxGroup feedback = {0x10ff, (uint16_t)(20 + id), SHB_GROUP_RESPONSE, 8,
                                shb_percent_to_dpt(pct)};
        n = shb_knx_encode(&feedback, true, tp);
        CHECK(shb_knx_decode(tp, n, &decoded) && decoded.operation == SHB_GROUP_RESPONSE &&
              decoded.value == 153);
    }
}
int main(void) {
    brightness();
    inputs();
    gateway();
    pending();
    protocols();
    mapping_and_session();
    software_chain();
    printf("OK: %u checks; software only, no hardware validation.\n", checks);
    return 0;
}
