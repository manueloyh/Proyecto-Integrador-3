#include "brightness.h"
bool shb_brightness_valid(const ShbBrightness *c) {
    if (!c)
        return false;
    for (unsigned i = 0; i < 3; ++i)
        if (c->level[i] == 0 || c->level[i] == 255)
            return false;
    return c->level[0] != c->level[1] && c->level[0] != c->level[2] && c->level[1] != c->level[2];
}
ShbBand shb_band(uint8_t p) {
    return p <= 20 ? SHB_LOW : p <= 60 ? SHB_MED : SHB_HIGH;
}
bool shb_observed_percent(const ShbBrightness *c, uint8_t level, uint8_t *p) {
    static const uint8_t equivalent[] = {20, 60, 100};
    if (!p || !shb_brightness_valid(c))
        return false;
    if (level == 0) {
        *p = 0;
        return true;
    }
    for (unsigned i = 0; i < 3; ++i)
        if (level == c->level[i]) {
            *p = equivalent[i];
            return true;
        }
    return false;
}
uint8_t shb_dpt_to_percent(uint8_t raw) {
    return (uint8_t)(((uint16_t)raw * 100 + 127) / 255);
}
uint8_t shb_percent_to_dpt(uint8_t p) {
    return (uint8_t)(((uint16_t)p * 255 + 50) / 100);
}
