#include "dali_protocol.h"
bool shb_dali_frame(uint8_t a, ShbDaliCommand c, uint8_t level, uint8_t out[2]) {
    if (!out || a > 63)
        return false;
    out[0] = (uint8_t)((a << 1) | 1);
    switch (c) {
    case SHB_DALI_OFF:
        out[1] = 0;
        break;
    case SHB_DALI_LEVEL:
        if (level == 0 || level == 255)
            return false;
        out[0] &= 0xfe;
        out[1] = level;
        break;
    case SHB_DALI_STATUS:
        out[1] = 0x90;
        break;
    case SHB_DALI_ACTUAL_LEVEL:
        out[1] = 0xa0;
        break;
    case SHB_DALI_PRESENT:
        out[1] = 0x91;
        break;
    default:
        return false;
    }
    return true;
}
void shb_dali_halves(const uint8_t frame[2], uint8_t out[38]) {
    out[0] = 0;
    out[1] = 1;
    for (unsigned i = 0; i < 16; ++i) {
        uint8_t bit = (uint8_t)((frame[i / 8] >> (7 - i % 8)) & 1);
        out[2 + i * 2] = (uint8_t)!bit;
        out[3 + i * 2] = bit;
    }
    for (unsigned i = 34; i < 38; ++i)
        out[i] = 1;
}
