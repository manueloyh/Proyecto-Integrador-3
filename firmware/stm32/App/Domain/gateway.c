#include "gateway.h"
#include <string.h>
static bool usable(const ShbGateway *g, uint8_t id) {
    return g->ready && id < SHB_SLAVES && g->config[id].enabled;
}
static void retarget(ShbGateway *g, uint8_t id) {
    ShbSlaveState *s = &g->slave[id];
    uint8_t target = s->desired_on ? g->config[id].brightness.level[s->desired_band] : 0;
    if (target == s->target_level)
        return;
    s->target_level = target;
    ++s->revision;
    ++s->operation_id;
    s->on_valid = s->level_valid = false;
    s->operation = SHB_PENDING;
}
bool shb_gateway_init(ShbGateway *g, const ShbSlaveConfig c[SHB_SLAVES], uint8_t pot) {
    memset(g, 0, sizeof(*g));
    if (pot > 100)
        return false;
    for (unsigned i = 0; i < SHB_SLAVES; ++i) {
        if (c[i].enabled && (c[i].short_address > 63 || !shb_brightness_valid(&c[i].brightness)))
            return false;
    }
    if (c[0].enabled && c[1].enabled && c[0].short_address == c[1].short_address)
        return false;
    memcpy(g->config, c, sizeof(g->config));
    g->physical_reference = pot;
    g->physical_band = shb_band(pot);
    for (unsigned i = 0; i < SHB_SLAVES; ++i) {
        g->slave[i].desired_percent = pot;
        g->slave[i].desired_band = shb_band(pot);
        g->slave[i].source = SHB_PHYSICAL;
    }
    return true;
}
bool shb_gateway_onoff(ShbGateway *g, uint8_t id, bool on) {
    if (!usable(g, id))
        return false;
    g->slave[id].desired_on = on;
    retarget(g, id);
    return true;
}
bool shb_gateway_toggle(ShbGateway *g, uint8_t id) {
    if (!usable(g, id))
        return false;
    return shb_gateway_onoff(g, id, !g->slave[id].desired_on);
}
bool shb_gateway_brightness(ShbGateway *g, uint8_t id, uint8_t p) {
    if (!usable(g, id) || p == 0 || p > 100)
        return false;
    ShbSlaveState *s = &g->slave[id];
    s->desired_percent = p;
    s->desired_band = shb_band(p);
    s->source = SHB_KNX;
    retarget(g, id);
    return true;
}
bool shb_gateway_pot(ShbGateway *g, uint8_t p, ShbBand b) {
    if (!g->ready || p > 100 || (unsigned)b > SHB_HIGH)
        return false;
    bool takeover = false;
    for (unsigned i = 0; i < SHB_SLAVES; ++i)
        if (g->config[i].enabled && g->slave[i].source == SHB_KNX)
            takeover = true;
    int delta = (int)p - g->physical_reference;
    if (!takeover && delta > -3 && delta < 3 && b == g->physical_band)
        return true;
    for (uint8_t i = 0; i < SHB_SLAVES; ++i) {
        if (!g->config[i].enabled)
            continue;
        ShbSlaveState *s = &g->slave[i];
        s->desired_percent = p;
        s->desired_band = b;
        s->source = SHB_PHYSICAL;
        retarget(g, i);
    }
    g->physical_reference = p;
    g->physical_band = b;
    return true;
}
bool shb_gateway_target(const ShbGateway *g, uint8_t id, ShbActuation *out) {
    if (!out || !usable(g, id))
        return false;
    const ShbSlaveState *s = &g->slave[id];
    *out = (ShbActuation){id, g->config[id].short_address, s->target_level, s->revision,
                          s->operation_id};
    return true;
}
bool shb_gateway_result(ShbGateway *g, const ShbActuation *r, bool ov, bool on, bool lv,
                        uint8_t level, uint32_t now) {
    if (!r || !usable(g, r->slave_id))
        return false;
    ShbSlaveState *s = &g->slave[r->slave_id];
    if (s->operation != SHB_PENDING || r->revision != s->revision ||
        r->operation_id != s->operation_id || r->level != s->target_level ||
        r->short_address != g->config[r->slave_id].short_address)
        return false;
    s->on_valid = ov;
    s->level_valid = lv && level != 255;
    if (ov)
        s->observed_on = on;
    if (s->level_valid)
        s->observed_level = level;
    s->observed_at_ms = now;
    s->observed_revision = s->revision;
    s->operation = ov && s->level_valid && on == s->desired_on && level == s->target_level
                       ? SHB_VERIFIED
                       : SHB_FAILED;
    return true;
}
