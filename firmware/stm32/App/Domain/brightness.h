#ifndef SHB_BRIGHTNESS_H
#define SHB_BRIGHTNESS_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { SHB_LOW, SHB_MED, SHB_HIGH } ShbBand;
typedef struct {
    uint8_t level[3];
} ShbBrightness;
bool shb_brightness_valid(const ShbBrightness *config);
ShbBand shb_band(uint8_t percent);
bool shb_observed_percent(const ShbBrightness *config, uint8_t level, uint8_t *percent);
uint8_t shb_dpt_to_percent(uint8_t raw);
uint8_t shb_percent_to_dpt(uint8_t percent);
#endif
