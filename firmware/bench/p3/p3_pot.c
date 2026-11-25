#include "p3_pot.h"

volatile P3Pot g_p3_pot;

void p3_pot_init(volatile P3Pot *pot, unsigned adc_min, unsigned adc_max, bool reversed) {
    *pot = (P3Pot){
        .version = 1, .adc_min = adc_min, .adc_max = adc_max, .reversed = reversed,
        .output_off = 1
    };
}

bool p3_pot_sample(volatile P3Pot *pot, unsigned adc) {
    pot->raw = adc;
    if (adc > P3_POT_ADC_MAX || pot->adc_max > P3_POT_ADC_MAX ||
        pot->adc_min >= pot->adc_max) {
        ++pot->rejected_samples;
        pot->ready = 0;
        pot->valid_samples = 0;
        pot->write_index = 0;
        pot->sum = 0;
        return false;
    }

    ++pot->accepted_samples;
    unsigned index = pot->write_index;
    if (pot->valid_samples == P3_POT_WINDOW) {
        pot->sum -= pot->window[index];
    } else {
        ++pot->valid_samples;
    }
    pot->window[index] = (uint16_t)adc;
    pot->sum += adc;
    pot->write_index = (index + 1u) % P3_POT_WINDOW;
    if (pot->valid_samples < P3_POT_WINDOW) return false;

    pot->filtered = (pot->sum + P3_POT_WINDOW / 2u) / P3_POT_WINDOW;
    unsigned low = pot->adc_min;
    unsigned high = pot->adc_max;
    unsigned filtered = pot->filtered;
    if (filtered < low) filtered = low;
    if (filtered > high) filtered = high;
    unsigned span = high - low;
    unsigned position = ((filtered - low) * P3_POT_POSITION_MAX + span / 2u) / span;
    if (pot->reversed) position = P3_POT_POSITION_MAX - position;
    pot->position = position;
    pot->percent = (position * 100u + P3_POT_POSITION_MAX / 2u) / P3_POT_POSITION_MAX;

    unsigned off=pot->output_off;
    if (position<=P3_POT_OFF_POSITION) off=1;
    else if (position>=P3_POT_ON_POSITION) off=0;
    if (pot->ready) {
        unsigned committed = pot->committed_position;
        unsigned distance = position > committed ? position - committed : committed - position;
        if (distance == 0 && off==pot->output_off) return false;
        /* Endpoints remain reachable even within the noise deadband. Slow
         * movement accumulates against the last selected position. */
        if (distance < P3_POT_HYSTERESIS && off==pot->output_off &&
            position > 0 && position < P3_POT_POSITION_MAX)
            return false;
    }
    pot->committed_position = position;
    pot->output_off = off;
    pot->ready = 1;
    ++pot->revision;
    return true;
}

unsigned p3_pot_level(const volatile P3Pot *pot, unsigned minimum, unsigned maximum) {
    if (!pot->ready || minimum == 0 || minimum > maximum || maximum > 254u)
        return P3_POT_LEVEL_UNKNOWN;
    unsigned span = maximum - minimum;
    return minimum + (pot->committed_position * span + P3_POT_POSITION_MAX / 2u) /
                     P3_POT_POSITION_MAX;
}

unsigned p3_pot_output(unsigned position, bool off, unsigned minimum, unsigned maximum) {
    if (position>P3_POT_POSITION_MAX || minimum==0 || minimum>maximum || maximum>254u)
        return P3_POT_LEVEL_UNKNOWN;
    if (off) return 0;
    if (position<P3_POT_ON_POSITION) position=P3_POT_ON_POSITION;
    unsigned travel=P3_POT_POSITION_MAX-P3_POT_ON_POSITION;
    return minimum+((position-P3_POT_ON_POSITION)*(maximum-minimum)+travel/2u)/travel;
}

void p3_pot_tick(volatile P3Pot *pot, uint32_t now) {
    if (!pot->simulation_enabled) return;
    if (pot->sampling_started && now - pot->last_sample_ms < P3_POT_SAMPLE_MS) return;
    pot->sampling_started = 1;
    pot->last_sample_ms = now;
    /* One current reading per service call, without backfilling missed samples. */
    (void)p3_pot_sample(pot, pot->simulated_adc);
}
