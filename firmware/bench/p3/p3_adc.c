#include "p3_adc.h"
#include "stm32f1xx.h"

volatile P3Adc g_p3_adc;
static void reset_filter(volatile P3Pot *pot) {
    pot->ready=0;
    pot->valid_samples=0;
    pot->write_index=0;
    pot->sum=0;
    pot->sampling_started=0;
}
static void start_adc(uint32_t now) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_ADC1EN;
    /* PCLK2=8 MHz, ADC clock /2 = 4 MHz. Preserve every other bus clock. */
    RCC->CFGR &= ~(uint32_t)RCC_CFGR_ADCPRE;
    GPIOA->CRL &= ~(uint32_t)(15u << 16); /* PA4 analog, preserve PA0/PA1. */
    RCC->APB2RSTR |= RCC_APB2RSTR_ADC1RST;
    RCC->APB2RSTR &= ~(uint32_t)RCC_APB2RSTR_ADC1RST;
    ADC1->CR1=0;
    ADC1->CR2=0;
    ADC1->SMPR2=7u << 12; /* CH4, 239.5 acquisition cycles. */
    ADC1->SQR1=0;
    ADC1->SQR2=0;
    ADC1->SQR3=4;
    ADC1->SR=0;
    /* RM0008: software start selected, single right-aligned conversion. */
    ADC1->CR2=ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG;
    ADC1->CR2 |= ADC_CR2_ADON;
    g_p3_adc.phase=ADC_SETTLING;
    g_p3_adc.since_ms=now;
    ++g_p3_adc.restarts;
}
void p3_adc_init(uint32_t now) {
    g_p3_adc=(P3Adc){.version=1};
    start_adc(now);
}
static void fail_adc(volatile P3Pot *pot, uint32_t now) {
    ADC1->CR2=0;
    ++g_p3_adc.timeouts;
    g_p3_adc.phase=ADC_FAILED;
    g_p3_adc.since_ms=now;
    reset_filter(pot); /* Keep the channels' last valid setpoints. */
}
void p3_adc_tick(volatile P3Pot *pot, uint32_t now) {
    uint32_t simulation=pot->simulation_enabled != 0;
    if (simulation != g_p3_adc.simulation) {
        g_p3_adc.simulation=simulation;
        reset_filter(pot); /* Never mix real and simulated filter samples. */
        if (simulation) ADC1->CR2=0;
        else start_adc(now);
    }
    if (simulation) {
        p3_pot_tick(pot,now);
        return;
    }
    uint32_t elapsed=now-g_p3_adc.since_ms;
    switch (g_p3_adc.phase) {
    case ADC_SETTLING:
        if (elapsed < 2u) break; /* Two tick boundaries guarantee >=1 ms settling. */
        ADC1->CR2 |= ADC_CR2_RSTCAL;
        g_p3_adc.phase=ADC_RESETTING;
        g_p3_adc.since_ms=now;
        break;
    case ADC_RESETTING:
        if (!(ADC1->CR2 & ADC_CR2_RSTCAL)) {
            ADC1->CR2 |= ADC_CR2_CAL;
            g_p3_adc.phase=ADC_CALIBRATING;
            g_p3_adc.since_ms=now;
        } else if (elapsed >= 10u) fail_adc(pot,now);
        break;
    case ADC_CALIBRATING:
        if (!(ADC1->CR2 & ADC_CR2_CAL)) {
            g_p3_adc.phase=ADC_IDLE;
            g_p3_adc.last_start_ms=now-P3_POT_SAMPLE_MS;
        } else if (elapsed >= 10u) fail_adc(pot,now);
        break;
    case ADC_IDLE:
        if (now-g_p3_adc.last_start_ms < P3_POT_SAMPLE_MS) break;
        ADC1->SR=0; /* Discard stale EOC; only a fresh conversion is consumed. */
        ADC1->CR2 |= ADC_CR2_SWSTART;
        g_p3_adc.last_start_ms=now;
        g_p3_adc.since_ms=now;
        g_p3_adc.phase=ADC_CONVERTING;
        break;
    case ADC_CONVERTING:
        if (ADC1->SR & ADC_SR_EOC) {
            unsigned value=ADC1->DR; /* Reading DR acknowledges EOC. */
            ++g_p3_adc.conversions;
            (void)p3_pot_sample(pot,value);
            g_p3_adc.phase=ADC_IDLE;
        } else if (elapsed >= 5u) fail_adc(pot,now);
        break;
    case ADC_FAILED:
        if (elapsed >= 1000u) start_adc(now);
        break;
    default:
        fail_adc(pot,now);
        break;
    }
}
