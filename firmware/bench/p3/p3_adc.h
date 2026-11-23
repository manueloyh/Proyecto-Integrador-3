#ifndef SHB_P3_ADC_H
#define SHB_P3_ADC_H
#include "p3_pot.h"
enum { ADC_SETTLING=1, ADC_RESETTING, ADC_CALIBRATING, ADC_IDLE, ADC_CONVERTING, ADC_FAILED };
typedef struct {
    uint32_t version, phase, since_ms, last_start_ms;
    uint32_t conversions, timeouts, restarts, simulation;
} P3Adc;
extern volatile P3Adc g_p3_adc;
/* Target clock contract: PCLK2=8 MHz. Init before enabling local SysTick work. */
void p3_adc_init(uint32_t now);
/* Single producer, called by Local_Debug SysTick. Never busy-waits. */
void p3_adc_tick(volatile P3Pot *pot, uint32_t now);
#endif
