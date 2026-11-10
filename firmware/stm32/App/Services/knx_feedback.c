#include "knx_feedback.h"
#include <string.h>
static void append(ShbFeedback *out, const ShbKnxMapping *m, uint8_t id, ShbKnxObject object,
                   uint8_t value, uint8_t read_mask) {
    unsigned i = out->count++;
    out->scaling[i] = object == SHB_STATE_BRIGHTNESS;
    out->group[i] =
        (ShbKnxGroup){m->source, m->channel[id].ga[object],
                      (read_mask & (1u << object)) ? SHB_GROUP_RESPONSE : SHB_GROUP_WRITE,
                      out->scaling[i] ? 8 : 1, value};
}
bool shb_feedback_build(const ShbKnxMapping *m, const ShbSlaveConfig *c, const ShbSlaveState *s,
                        uint8_t id, bool fault, bool read, ShbKnxObject requested,
                        ShbFeedback *out) {
    if (read && (requested < SHB_STATE_ONOFF || requested >= SHB_OBJECTS))
        return false;
    return shb_feedback_build_mask(m, c, s, id, fault, read ? (uint8_t)(1u << requested) : 0, out);
}
bool shb_feedback_build_mask(const ShbKnxMapping *m, const ShbSlaveConfig *c,
                             const ShbSlaveState *s, uint8_t id, bool fault, uint8_t read_mask,
                             ShbFeedback *out) {
    if (!out || !s || !c || !shb_knx_mapping_valid(m) || id >= 2 || !m->channel[id].enabled ||
        !c->enabled || (read_mask & 0x83u))
        return false;
    memset(out, 0, sizeof(*out));
    uint8_t percent = 0;
    bool brightness_valid =
        s->level_valid && shb_observed_percent(&c->brightness, s->observed_level, &percent);
    append(out, m, id, SHB_ONOFF_VALID, s->on_valid, read_mask);
    append(out, m, id, SHB_BRIGHTNESS_VALID, brightness_valid, read_mask);
    append(out, m, id, SHB_FAULT, fault, read_mask);
    if (s->on_valid && (!read_mask || (read_mask & (1u << SHB_STATE_ONOFF))))
        append(out, m, id, SHB_STATE_ONOFF, s->observed_on, read_mask);
    if (brightness_valid && (!read_mask || (read_mask & (1u << SHB_STATE_BRIGHTNESS))))
        append(out, m, id, SHB_STATE_BRIGHTNESS, shb_percent_to_dpt(percent), read_mask);
    return true;
}
