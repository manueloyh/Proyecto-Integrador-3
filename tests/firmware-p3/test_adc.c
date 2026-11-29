/* Real ADC adapter with CMSIS register doubles. Hardware clears flags below;
 * this checks software sequencing/timeouts, not electrical ADC performance. */
#include <stdio.h>
#include <string.h>
#include "stm32f1xx.h"
static RCC_TypeDef test_rcc;
static GPIO_TypeDef test_gpio;
static ADC_TypeDef test_adc;
#undef RCC
#undef GPIOA
#undef ADC1
#define RCC (&test_rcc)
#define GPIOA (&test_gpio)
#define ADC1 (&test_adc)
#include "../../Software/firmware/bench/p3/p3_adc.c"
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL ADC line %d: %s\n",__LINE__,#x); return 1; } } while (0)
static void tick(uint32_t now) { p3_adc_tick(&g_p3_pot,now); }
static void boot(uint32_t now) {
    memset(&test_rcc,0,sizeof test_rcc);
    memset(&test_gpio,0,sizeof test_gpio);
    memset(&test_adc,0,sizeof test_adc);
    test_gpio.CRL=0x44444444u;
    test_rcc.CFGR=RCC_CFGR_SW_HSE | RCC_CFGR_ADCPRE;
    p3_pot_init(&g_p3_pot,P3_POT_DEFAULT_MIN,P3_POT_DEFAULT_MAX,false);
    p3_adc_init(now);
}
static void calibrate(uint32_t now) {
    tick(now+2);
    test_adc.CR2 &= ~(uint32_t)ADC_CR2_RSTCAL;
    tick(now+3);
    test_adc.CR2 &= ~(uint32_t)ADC_CR2_CAL;
    tick(now+4);
}
static void conversion(uint32_t now,unsigned value) {
    tick(now);
    test_adc.CR2 &= ~(uint32_t)ADC_CR2_SWSTART;
    test_adc.DR=value;
    test_adc.SR=ADC_SR_EOC;
    tick(now+1);
    test_adc.SR=0; /* Model read-to-clear DR. */
}
int main(void) {
    boot(0);
    CHECK(g_p3_adc.phase==ADC_SETTLING && g_p3_adc.restarts==1);
    CHECK((test_rcc.APB2ENR & (RCC_APB2ENR_IOPAEN|RCC_APB2ENR_ADC1EN))==(RCC_APB2ENR_IOPAEN|RCC_APB2ENR_ADC1EN));
    CHECK(test_rcc.CFGR==RCC_CFGR_SW_HSE);
    CHECK(test_gpio.CRL==0x44404444u); /* PA0/1 untouched. */
    CHECK(test_adc.SMPR2==(7u<<12) && test_adc.SQR3==4 && test_adc.SQR1==0);
    CHECK(test_adc.CR2==(ADC_CR2_ADON|ADC_CR2_EXTSEL|ADC_CR2_EXTTRIG));
    tick(0); CHECK(!(test_adc.CR2 & ADC_CR2_RSTCAL));
    tick(1); CHECK(g_p3_adc.phase==ADC_SETTLING);
    tick(2); CHECK(g_p3_adc.phase==ADC_RESETTING && (test_adc.CR2&ADC_CR2_RSTCAL));
    tick(3); CHECK(!(test_adc.CR2&ADC_CR2_CAL));
    test_adc.CR2 &= ~(uint32_t)ADC_CR2_RSTCAL;
    tick(4); CHECK(g_p3_adc.phase==ADC_CALIBRATING && (test_adc.CR2&ADC_CR2_CAL));
    tick(5); CHECK(g_p3_adc.phase==ADC_CALIBRATING);
    test_adc.CR2 &= ~(uint32_t)ADC_CR2_CAL;
    tick(6); CHECK(g_p3_adc.phase==ADC_IDLE);
    test_adc.SR=ADC_SR_EOC; test_adc.DR=4095; /* Stale EOC discarded. */
    tick(7); CHECK(test_adc.SR==0 && (test_adc.CR2&ADC_CR2_SWSTART));
    tick(8); CHECK(g_p3_adc.conversions==0 && g_p3_pot.accepted_samples==0);
    test_adc.DR=1024; test_adc.SR=ADC_SR_EOC; tick(9); test_adc.SR=0;
    CHECK(g_p3_adc.conversions==1 && g_p3_pot.accepted_samples==1);
    tick(7+P3_POT_SAMPLE_MS-1); CHECK(g_p3_adc.phase==ADC_IDLE);
    for (unsigned i=1;i<=3;++i) conversion(7+P3_POT_SAMPLE_MS*i,1024);
    CHECK(g_p3_pot.ready && g_p3_pot.filtered==1024 && g_p3_pot.percent==50);
    CHECK(g_p3_adc.conversions==4 && !g_p3_adc.timeouts);
    for (unsigned i=4;i<=7;++i) conversion(7+P3_POT_SAMPLE_MS*i,2048);
    CHECK(g_p3_pot.committed_position==4095);
    CHECK(p3_pot_level(&g_p3_pot,149,254)==254);
    unsigned previous=g_p3_adc.conversions;
    tick(1000); CHECK(g_p3_adc.phase==ADC_CONVERTING); /* One current conversion, no catch-up. */
    tick(1005); CHECK(g_p3_adc.phase==ADC_FAILED && g_p3_adc.timeouts==1);
    CHECK(g_p3_adc.conversions==previous && !g_p3_pot.ready && g_p3_pot.committed_position==4095);
    tick(2004); CHECK(g_p3_adc.phase==ADC_FAILED);
    tick(2005); CHECK(g_p3_adc.phase==ADC_SETTLING && g_p3_adc.restarts==2);
    calibrate(2005);
    for (unsigned i=0;i<4;++i) conversion(2009+20*i,0);
    CHECK(g_p3_pot.ready && g_p3_pot.committed_position==0);
    CHECK(p3_pot_level(&g_p3_pot,149,254)==149);
    g_p3_pot.simulation_enabled=1; g_p3_pot.simulated_adc=1024;
    tick(2090); CHECK(test_adc.CR2==0 && g_p3_adc.simulation && !g_p3_pot.ready);
    CHECK(g_p3_pot.valid_samples==1);
    tick(2090+P3_POT_SAMPLE_MS-1); CHECK(g_p3_pot.valid_samples==1);
    for (unsigned i=1;i<=3;++i) tick(2090+P3_POT_SAMPLE_MS*i);
    CHECK(g_p3_pot.ready && g_p3_pot.percent==50);
    g_p3_pot.simulation_enabled=0; tick(2151);
    CHECK(!g_p3_adc.simulation && !g_p3_pot.ready && g_p3_pot.valid_samples==0);
    calibrate(2151);
    for (unsigned i=0;i<4;++i) conversion(2155+20*i,2048);
    CHECK(g_p3_pot.ready && g_p3_pot.filtered==2048); /* No old simulated samples. */
    /* Calibration reset, calibration and conversion each have finite deadlines. */
    boot(0); tick(2); tick(12);
    CHECK(g_p3_adc.phase==ADC_FAILED && g_p3_adc.timeouts==1);
    boot(0); tick(2); test_adc.CR2 &= ~(uint32_t)ADC_CR2_RSTCAL; tick(3); tick(13);
    CHECK(g_p3_adc.phase==ADC_FAILED && g_p3_adc.timeouts==1);
    /* Millisecond wrap does not block calibration, cadence or timeout. */
    boot(UINT32_MAX-2u); calibrate(UINT32_MAX-2u);
    CHECK(g_p3_adc.phase==ADC_IDLE);
    conversion(2,1024); CHECK(g_p3_adc.conversions==1);
    tick(2+P3_POT_SAMPLE_MS-1); CHECK(g_p3_adc.phase==ADC_IDLE);
    tick(2+P3_POT_SAMPLE_MS); tick(7+P3_POT_SAMPLE_MS); CHECK(g_p3_adc.phase==ADC_FAILED);
    /* A delayed ISR never invents conversions from an unread DR. */
    boot(0); calibrate(0); tick(1000); tick(100000);
    CHECK(g_p3_adc.conversions==0 && g_p3_pot.accepted_samples==0 && g_p3_adc.phase==ADC_FAILED);
    printf("%u ADC adapter checks passed; register doubles, no hardware\n",checks);
    return 0;
}
