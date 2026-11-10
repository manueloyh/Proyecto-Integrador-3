#include "inputs.h"
#include <string.h>
bool shb_switch_sample(ShbSwitch *s, bool level) {
    if (s->count == 0 || level != s->candidate) {
        s->candidate = level;
        s->count = 1;
    } else if (s->count < 3)
        ++s->count;
    if (s->count < 3)
        return false;
    if (!s->initialized) {
        s->stable = level;
        s->initialized = true;
        return false;
    }
    if (s->stable == level)
        return false;
    s->stable = level;
    return true;
}
bool shb_analog_init(ShbAnalog *s, ShbAdcCalibration c) {
    memset(s, 0, sizeof(*s));
    if (c.minimum >= c.maximum || c.maximum > 4095)
        return false;
    s->calibration = c;
    return true;
}
bool shb_analog_sample(ShbAnalog *s, uint16_t adc) {
    if (adc > 4095 || s->calibration.maximum <= s->calibration.minimum)
        return false;
    s->samples[s->index] = adc;
    s->index = (uint8_t)((s->index + 1) % 4);
    if (s->count < 4)
        ++s->count;
    if (s->count < 4)
        return false;
    uint32_t sum = 0;
    for (unsigned i = 0; i < 4; ++i)
        sum += s->samples[i];
    uint32_t average = sum / 4;
    ShbAdcCalibration c = s->calibration;
    if (average < c.minimum)
        average = c.minimum;
    if (average > c.maximum)
        average = c.maximum;
    uint8_t p = (uint8_t)(((average - c.minimum) * 100) / (c.maximum - c.minimum));
    if (c.reversed)
        p = (uint8_t)(100 - p);
    ShbBand b = shb_band(p);
    s->percent = p;
    if (!s->initialized) {
        s->initialized = true;
        s->band = s->candidate_band = b;
        s->movement_reference = p;
        s->band_count = 2;
        return true;
    }
    if (b != s->candidate_band) {
        s->candidate_band = b;
        s->band_count = 1;
    } else if (s->band_count < 2)
        ++s->band_count;
    bool changed = s->band_count >= 2 && s->band != b;
    if (changed)
        s->band = b;
    if (p != s->movement_reference || changed) {
        s->movement_reference = p;
        return true;
    }
    return false;
}
