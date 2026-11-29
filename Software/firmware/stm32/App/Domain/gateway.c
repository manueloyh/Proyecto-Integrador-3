#include "gateway.h"
#include <string.h>
static bool valid(const ShbGateway *g, uint8_t id) {
    return g && g->configured && id < SHB_CHANNELS && g->config[id].enabled;
}
static void target(ShbGateway *g, uint8_t id, uint8_t level) {
    ShbChannelState *s = &g->channel[id];
    if (s->target == level && s->operation != SHB_FAILED) return;
    s->target = level;
    if (level) s->recall = level;
    ++s->revision;
    s->on_valid = s->level_valid = false;
    s->operation = SHB_PENDING;
}
static void advance(ShbGateway *g, uint8_t id, uint32_t now) {
    ShbChannelState *s = &g->channel[id];
    if (!s->relative_active) return;
    uint32_t elapsed = now - s->relative_started_ms;
    if (elapsed >= s->relative_duration_ms) {
        s->position = s->relative_end; s->relative_active = false;
    } else {
        uint32_t distance = s->relative_end > s->relative_start ?
            s->relative_end - s->relative_start : s->relative_start - s->relative_end;
        uint16_t delta = (uint16_t)(distance * elapsed / s->relative_duration_ms);
        s->position = s->relative_end >= s->relative_start ?
            (uint16_t)(s->relative_start + delta) : (uint16_t)(s->relative_start - delta);
    }
    target(g, id, shb_position_level(s->position, g->config[id].minimum, g->config[id].maximum));
}
bool shb_gateway_init(ShbGateway *g, const ShbChannelConfig c[SHB_CHANNELS], uint32_t travel) {
    if (!g) return false;
    memset(g, 0, sizeof(*g));
    if (!c || travel == 0 || travel > 60000) return false;
    for (unsigned i = 0; i < SHB_CHANNELS; ++i)
        if (c[i].enabled && (c[i].address > 63 || !shb_limits_valid(c[i].minimum, c[i].maximum))) return false;
    if (c[0].enabled && c[1].enabled && c[0].address == c[1].address) return false;
    memcpy(g->config, c, sizeof(g->config));
    g->configured = true; g->relative_travel_ms = travel;
    for (unsigned i = 0; i < SHB_CHANNELS; ++i) {
        g->channel[i].revision = 1;
        g->channel[i].recall = c[i].minimum;
        g->channel[i].initializing = c[i].enabled;
        g->channel[i].observed_level = SHB_LEVEL_UNKNOWN;
        g->channel[i].operation = SHB_PENDING;
    }
    return true;
}
void shb_gateway_tick(ShbGateway *g, uint32_t now) {
    if (!g || !g->configured) return;
    for (uint8_t i = 0; i < SHB_CHANNELS; ++i) if (valid(g, i)) advance(g, i, now);
}
void shb_gateway_host(ShbGateway *g, bool active, uint32_t now) {
    if (!g || !g->configured) return;
    if (!active) {
        shb_gateway_tick(g, now);
        for (unsigned i = 0; i < SHB_CHANNELS; ++i) g->channel[i].relative_active = false;
    }
    g->host_active = active;
}
ShbResult shb_gateway_local(ShbGateway *g, uint8_t id, const ShbLocalEdit *e) {
    if (!valid(g, id) || !e || (e->edit_valid && e->position > SHB_POSITION_MAX)) return SHB_INVALID;
    ShbChannelState *s = &g->channel[id];
    if (!s->ready) return SHB_NOT_READY;
    if (s->local_seen && (int32_t)(e->sequence - s->local_sequence) <= 0) return SHB_STALE;
    s->local_sequence = e->sequence; s->local_seen = true;
    s->selected = e->selected;
    if (e->selected || e->edit_valid) s->relative_active = false;
    if (e->edit_valid) {
        uint8_t level = (uint8_t)shb_local_level(e->position, e->off, g->config[id].minimum, g->config[id].maximum);
        s->position = shb_level_position(level, g->config[id].minimum, g->config[id].maximum);
        target(g, id, level);
    }
    return SHB_OK;
}
static ShbResult remote(const ShbGateway *g, uint8_t id) {
    if (!valid(g, id)) return SHB_INVALID;
    if (!g->host_active) return SHB_HOST_OFFLINE;
    if (!g->channel[id].ready) return SHB_NOT_READY;
    return g->channel[id].selected ? SHB_LOCAL_PRIORITY : SHB_OK;
}
ShbResult shb_gateway_onoff(ShbGateway *g, uint8_t id, bool on, uint32_t now) {
    ShbResult r = remote(g, id); if (r != SHB_OK) return r;
    ShbChannelState *s = &g->channel[id];
    advance(g, id, now); s->relative_active = false;
    uint8_t level = on ? s->recall : 0;
    s->position = shb_level_position(level, g->config[id].minimum, g->config[id].maximum);
    target(g, id, level); return SHB_OK;
}
ShbResult shb_gateway_relative(ShbGateway *g, uint8_t id, uint8_t value, uint32_t now) {
    if (value > 15) return SHB_INVALID;
    ShbResult r = remote(g, id); if (r != SHB_OK) return r;
    ShbChannelState *s = &g->channel[id];
    advance(g, id, now); s->relative_active = false;
    unsigned step = value & 7u;
    if (!step) return SHB_OK; /* Both00 and08 stop, regardless of prior direction. */
    bool up = (value & 8u) != 0;
    if (!s->target) {
        if (!up) return SHB_OK;
        s->position = 1; target(g, id, g->config[id].minimum);
    }
    uint16_t delta = (uint16_t)(SHB_BRIGHTNESS_FULL >> (step - 1));
    uint16_t end = up ? (uint16_t)(s->position + delta) : s->position > delta ? (uint16_t)(s->position - delta) : 1;
    if (end > SHB_BRIGHTNESS_FULL) end = SHB_BRIGHTNESS_FULL;
    s->relative_start = s->position; s->relative_end = end; s->relative_started_ms = now;
    uint32_t distance = end > s->position ? end - s->position : s->position - end;
    s->relative_duration_ms = (distance * g->relative_travel_ms + SHB_BRIGHTNESS_FULL - 1) / SHB_BRIGHTNESS_FULL;
    s->relative_active = distance != 0;
    return SHB_OK;
}
bool shb_gateway_target(const ShbGateway *g, uint8_t id, uint32_t now, ShbActuation *out) {
    if (!valid(g, id) || !out) return false;
    const ShbChannelState *s = &g->channel[id];
    if (s->operation != SHB_PENDING || (s->sent_valid && s->sent_revision == s->revision) ||
        (s->sent_valid && s->target != 0 &&
        now - s->last_sent_ms < SHB_TARGET_INTERVAL_MS)) return false;
    *out = (ShbActuation){id, g->config[id].address, s->target, s->revision};
    return true;
}
static bool current(const ShbGateway *g, const ShbActuation *r) {
    return r && valid(g, r->channel) && g->config[r->channel].address == r->address &&
           g->channel[r->channel].revision == r->revision && g->channel[r->channel].target == r->level;
}
bool shb_gateway_sent(ShbGateway *g, const ShbActuation *r, uint32_t now) {
    if (!current(g, r) || g->channel[r->channel].operation != SHB_PENDING) return false;
    ShbChannelState *s = &g->channel[r->channel];
    if (s->sent_valid && s->sent_revision == r->revision) return false;
    s->sent = r->level; s->sent_valid = true; s->sent_revision = r->revision; s->last_sent_ms = now;
    return true;
}
bool shb_gateway_observe(ShbGateway *g, const ShbActuation *r, bool ov, bool on, bool lv, uint16_t level, uint32_t now) {
    if (!current(g, r) || g->channel[r->channel].operation != SHB_PENDING) return false;
    ShbChannelState *s = &g->channel[r->channel];
    s->on_valid = ov; s->level_valid = lv && level <= 254;
    s->observed_on = on; s->observed_level = s->level_valid ? level : SHB_LEVEL_UNKNOWN;
    s->observed_ms = now; s->observed_revision = s->revision;
    bool match = ov && s->level_valid && on == (s->target != 0) && level == s->target;
    s->operation = match ? SHB_VERIFIED : SHB_FAILED;
    if (s->initializing) { s->initializing = false; s->ready = match && s->target == 0; }
    return true;
}
void shb_gateway_recover(ShbGateway *g, uint8_t id) {
    if (!valid(g, id)) return;
    ShbChannelState *s = &g->channel[id];
    s->ready = false; s->initializing = true; s->relative_active = false;
    s->on_valid = s->level_valid = s->sent_valid = false;
    s->target = 0; s->position = 0; ++s->revision; s->operation = SHB_PENDING;
}

bool shb_gateway_configure(ShbGateway *g, uint8_t id, ShbChannelConfig c) {
    if (!g || !g->configured || id >= SHB_CHANNELS || !c.enabled || c.address > 63 ||
        !shb_limits_valid(c.minimum,c.maximum)) return false;
    for (unsigned j=0;j<SHB_CHANNELS;++j)
        if (j!=id && g->config[j].enabled && g->config[j].address==c.address) return false;
    uint32_t revision=g->channel[id].revision+1;
    g->config[id]=c;
    memset(&g->channel[id],0,sizeof(g->channel[id]));
    g->channel[id].revision=revision; g->channel[id].initializing=true;
    g->channel[id].recall=c.minimum; g->channel[id].observed_level=SHB_LEVEL_UNKNOWN;
    return true;
}
