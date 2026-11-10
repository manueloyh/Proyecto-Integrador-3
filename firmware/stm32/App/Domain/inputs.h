#ifndef SHB_INPUTS_H
#define SHB_INPUTS_H
#include "brightness.h"
/* Call once per real 20 ms sample. No synthetic samples at startup. */
typedef struct {
    bool candidate, stable, initialized;
    uint8_t count;
} ShbSwitch;
bool shb_switch_sample(ShbSwitch *input, bool level);
typedef struct {
    uint16_t minimum, maximum;
    bool reversed;
} ShbAdcCalibration;
typedef struct {
    ShbAdcCalibration calibration;
    uint16_t samples[4];
    uint8_t index, count;
    uint8_t percent, movement_reference, band_count;
    ShbBand band, candidate_band;
    bool initialized;
} ShbAnalog;
bool shb_analog_init(ShbAnalog *input, ShbAdcCalibration calibration);
/* true = first valid sample, >=1 percentage point motion or stabilized band change.
 * percent and band are a pair: band changes only after two matching averages. */
bool shb_analog_sample(ShbAnalog *input, uint16_t adc);
#endif
