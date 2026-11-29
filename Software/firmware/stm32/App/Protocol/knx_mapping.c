#include "knx_mapping.h"
bool shb_knx_mapping_valid(const ShbKnxMapping *m) {
    if (!m) return false;
    for (unsigned i = 0; i < SHB_CHANNELS; ++i) {
        if (!m->channel[i].enabled) continue;
        for (unsigned o = 0; o < SHB_OBJECTS; ++o) {
            uint16_t ga = m->channel[i].ga[o];
            if (ga == 0 || ga == SHB_GA_UNCONFIGURED) return false;
            for (unsigned j = 0; j <= i; ++j) {
                if (!m->channel[j].enabled) continue;
                for (unsigned k = 0; k < (j == i ? o : SHB_OBJECTS); ++k)
                    if (m->channel[j].ga[k] == ga) return false;
            }
        }
    }
    return true;
}
bool shb_knx_map(const ShbKnxMapping *m, const ShbKnxGroup *g, ShbKnxEvent *out) {
    if (!out || !g || !shb_knx_mapping_valid(m)) return false;
    for (uint8_t i = 0; i < SHB_CHANNELS; ++i) {
        if (!m->channel[i].enabled) continue;
        for (unsigned o = 0; o < SHB_OBJECTS; ++o) {
            if (g->destination != m->channel[i].ga[o]) continue;
            bool read = g->operation == SHB_GROUP_READ && g->size == 0 && o == SHB_STATE_ONOFF;
            bool write = g->operation == SHB_GROUP_WRITE && g->size == 6 &&
                         ((o == SHB_CMD_ONOFF && g->value <= 1) ||
                          (o == SHB_CMD_RELATIVE && g->value <= 15));
            if (!read && !write) return false;
            *out = (ShbKnxEvent){i, g->value, (ShbKnxObject)o, read};
            return true;
        }
    }
    return false;
}
