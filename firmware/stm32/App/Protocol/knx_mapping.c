#include "knx_mapping.h"
bool shb_knx_mapping_valid(const ShbKnxMapping *m) {
    if (!m || m->source == 0 || m->source == 0xffff)
        return false;
    for (unsigned i = 0; i < SHB_SLAVES; ++i) {
        if (!m->channel[i].enabled)
            continue;
        for (unsigned o = 0; o < SHB_OBJECTS; ++o) {
            uint16_t ga = m->channel[i].ga[o];
            if (ga == SHB_GA_UNCONFIGURED || ga == 0)
                return false;
            for (unsigned j = 0; j <= i; ++j) {
                if (!m->channel[j].enabled)
                    continue;
                unsigned limit = j == i ? o : SHB_OBJECTS;
                for (unsigned k = 0; k < limit; ++k)
                    if (m->channel[j].ga[k] == ga)
                        return false;
            }
        }
    }
    return true;
}
bool shb_knx_map(const ShbKnxMapping *m, const ShbKnxGroup *g, ShbKnxEvent *out) {
    if (!out || !g || !shb_knx_mapping_valid(m))
        return false;
    for (uint8_t i = 0; i < SHB_SLAVES; ++i) {
        if (!m->channel[i].enabled)
            continue;
        for (unsigned o = 0; o < SHB_OBJECTS; ++o) {
            if (g->destination != m->channel[i].ga[o])
                continue;
            bool read = g->operation == SHB_GROUP_READ && g->size == 0 && o >= SHB_STATE_ONOFF;
            uint8_t value = g->value;
            bool write = g->operation == SHB_GROUP_WRITE;
            if (o == SHB_CMD_ONOFF)
                write = write && g->size == 1 && value <= 1;
            else if (o == SHB_CMD_BRIGHTNESS) {
                value = shb_dpt_to_percent(value);
                write = write && g->size == 8 && value > 0;
            } else
                write = false;
            if (!read && !write)
                return false;
            *out = (ShbKnxEvent){i, value, (ShbKnxObject)o, read};
            return true;
        }
    }
    return false;
}
