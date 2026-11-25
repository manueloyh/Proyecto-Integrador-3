#include "host_ingress.h"
#include <string.h>
ShbResult shb_host_command(ShbGateway *g, const ShbKnxMapping *m, const ShbKvtFrame *f,
                           uint32_t now, ShbKnxEvent *query) {
    if (!g || !g->configured || !m || !f) return SHB_INVALID;
    if (!g->host_active) return SHB_HOST_OFFLINE;
    if (f->type != 1) return SHB_UNSUPPORTED;
    ShbKnxGroup group; ShbKnxEvent e;
    if (!shb_knx_decode(f->payload, f->length, &group) || !shb_knx_map(m, &group, &e)) return SHB_INVALID;
    if (!g->config[e.channel].enabled) return SHB_INVALID;
    if (e.read) { if (!query) return SHB_INVALID; *query = e; return SHB_QUERY_REQUIRED; }
    return e.object == SHB_CMD_ONOFF ? shb_gateway_onoff(g, e.channel, e.value != 0, now) :
                                     shb_gateway_relative(g, e.channel, e.value, now);
}
bool shb_host_onoff(const ShbGateway *g, const ShbKnxMapping *m, uint8_t id,
                     uint16_t source, uint8_t seq, bool response, ShbKvtFrame *out) {
    if (!g || !g->configured || !g->host_active || !out || id >= SHB_CHANNELS ||
        !g->config[id].enabled || !shb_knx_mapping_valid(m) || !m->channel[id].enabled ||
        source == 0 || source == 0xffff) return false;
    const ShbChannelState *s = &g->channel[id];
    if (!s->on_valid || s->observed_revision != s->revision) return false;
    ShbKnxGroup group = {source, m->channel[id].ga[SHB_STATE_ONOFF],
        response ? SHB_GROUP_RESPONSE : SHB_GROUP_WRITE, 1, s->observed_on ? 1 : 0};
    ShbKvtFrame f = {0};
    f.type = 2; f.seq = seq; f.length = (uint8_t)shb_knx_encode(&group, f.payload);
    if (!f.length) return false;
    *out = f;
    return true;
}
