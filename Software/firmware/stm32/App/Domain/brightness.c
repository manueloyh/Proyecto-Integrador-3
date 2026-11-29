#include "brightness.h"
bool shb_limits_valid(uint8_t lo, uint8_t hi) { return lo > 0 && lo <= hi && hi <= 254; }
uint16_t shb_local_level(uint16_t p, bool off, uint8_t lo, uint8_t hi) {
    if (p > SHB_POSITION_MAX || !shb_limits_valid(lo, hi)) return SHB_LEVEL_UNKNOWN;
    if (off) return 0;
    if (p < SHB_POT_ON_POSITION) p = SHB_POT_ON_POSITION;
    uint32_t travel = SHB_POSITION_MAX - SHB_POT_ON_POSITION;
    return (uint16_t)(lo + ((uint32_t)(p - SHB_POT_ON_POSITION) * (hi - lo) + travel / 2) / travel);
}
uint8_t shb_position_level(uint16_t p, uint8_t lo, uint8_t hi) {
    if (!p) return 0;
    if (p > SHB_BRIGHTNESS_FULL) p = SHB_BRIGHTNESS_FULL;
    return (uint8_t)(lo + ((uint32_t)(p - 1) * (hi - lo) + 3199u) / 6399u);
}
uint16_t shb_level_position(uint8_t level, uint8_t lo, uint8_t hi) {
    if (!level) return 0;
    if (level <= lo || lo == hi) return 1;
    if (level >= hi) return SHB_BRIGHTNESS_FULL;
    return (uint16_t)(1 + ((uint32_t)(level - lo) * 6399u + (hi - lo) / 2u) / (hi - lo));
}
