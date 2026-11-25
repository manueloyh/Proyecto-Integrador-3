#ifndef SHB_BRIGHTNESS_H
#define SHB_BRIGHTNESS_H
#include <stdbool.h>
#include <stdint.h>
#define SHB_POSITION_MAX 4095u
#define SHB_POT_ON_POSITION 123u
/* Logical KNX range: every DPT3 step (1..7) is an exact integer. */
#define SHB_BRIGHTNESS_FULL 6400u
#define SHB_LEVEL_UNKNOWN 256u
bool shb_limits_valid(uint8_t minimum, uint8_t maximum);
uint16_t shb_local_level(uint16_t position, bool off, uint8_t minimum, uint8_t maximum);
uint8_t shb_position_level(uint16_t position, uint8_t minimum, uint8_t maximum);
uint16_t shb_level_position(uint8_t level, uint8_t minimum, uint8_t maximum);
#endif
