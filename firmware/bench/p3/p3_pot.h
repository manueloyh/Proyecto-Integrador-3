#ifndef SHB_P3_POT_H
#define SHB_P3_POT_H
#include <stdbool.h>
#include <stdint.h>

#define P3_POT_WINDOW 4u
#define P3_POT_SAMPLE_MS 5u
#define P3_POT_ADC_MAX 4095u
#define P3_POT_POSITION_MAX 4095u
#define P3_POT_HYSTERESIS 16u
#define P3_POT_LEVEL_UNKNOWN 256u
#define P3_POT_OFF_POSITION 82u /* ~2%: enter OFF. */
#define P3_POT_ON_POSITION 123u /* ~3%: leave OFF. */
/* J3 1k rheostat: measured endpoints ~28/2003, trial 30..2000
 * confirmed by the user on 2026-11-19. Board-specific, recalibrate if changed. */
#define P3_POT_DEFAULT_MIN 30u
#define P3_POT_DEFAULT_MAX 2000u
/* Mounted knob: ADC rises counterclockwise; clockwise must increase brightness. */
#define P3_POT_DEFAULT_REVERSED true

typedef struct {
    uint32_t version, adc_min, adc_max, reversed;
    uint32_t raw, filtered, percent, position, committed_position;
    uint32_t ready, valid_samples, write_index, sum, revision;
    uint32_t accepted_samples, rejected_samples;
    uint32_t simulation_enabled, simulated_adc, last_sample_ms, sampling_started;
    uint16_t window[P3_POT_WINDOW];
    uint32_t output_off;
} P3Pot;

extern volatile P3Pot g_p3_pot;
void p3_pot_init(volatile P3Pot *pot, unsigned adc_min, unsigned adc_max, bool reversed);
/* Receives one conversion. Returns true when a new filtered position is selected. */
bool p3_pot_sample(volatile P3Pot *pot, unsigned adc);
unsigned p3_pot_level(const volatile P3Pot *pot, unsigned minimum, unsigned maximum);
/* Map one input snapshot to OFF or the gear's MIN..MAX range. */
unsigned p3_pot_output(unsigned position, bool off, unsigned minimum, unsigned maximum);
/* Simulation source; called by the ADC service in Local_Debug. */
void p3_pot_tick(volatile P3Pot *pot, uint32_t now);
#endif
