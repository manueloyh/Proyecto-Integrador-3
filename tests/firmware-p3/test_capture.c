/* Exercise the real P3 target ISR against register doubles. This is not a
 * peripheral emulator: capture events and read-to-clear effects are injected.
 * Never runs board_init, exchange, DMA, SysTick or any physical address. */
#include <stdio.h>
#include <string.h>
#include "stm32f1xx.h"
static RCC_TypeDef test_rcc;
static GPIO_TypeDef test_a, test_b, test_c;
static TIM_TypeDef test_tim1, test_tim2;
static DMA_TypeDef test_dma;
static DMA_Channel_TypeDef test_channel5;
static DBGMCU_TypeDef test_debug;
#undef RCC
#undef GPIOA
#undef GPIOB
#undef GPIOC
#undef TIM1
#undef TIM2
#undef DMA1
#undef DMA1_Channel5
#undef DBGMCU
#define RCC (&test_rcc)
#define GPIOA (&test_a)
#define GPIOB (&test_b)
#define GPIOC (&test_c)
#define TIM1 (&test_tim1)
#define TIM2 (&test_tim2)
#define DMA1 (&test_dma)
#define DMA1_Channel5 (&test_channel5)
#define DBGMCU (&test_debug)
#undef __NOP
#undef __DMB
#define __NOP() ((void)0)
#define __DMB() ((void)0)
#define __disable_irq() ((void)0)
#define __enable_irq() ((void)0)
#undef NVIC_SetPriority
#undef NVIC_EnableIRQ
#undef NVIC_ClearPendingIRQ
#define NVIC_SetPriority(irq, priority) ((void)(irq), (void)(priority))
#define NVIC_EnableIRQ(irq) ((void)(irq))
#define NVIC_ClearPendingIRQ(irq) ((void)(irq))
#define SysTick_Config(ticks) ((void)(ticks), 0u)
uint32_t SystemCoreClock = 8000000u;
void SystemCoreClockUpdate(void) { }
/* The unexecuted DMA setup casts ARM addresses to uint32_t. Host pointer
 * width differs; do not suppress this warning in the production ARM build. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
#define main p3_unused_target_main
#ifndef P3_TARGET_SOURCE
#define P3_TARGET_SOURCE "../../Software/firmware/bench/p3/p3_target.c"
#endif
#include P3_TARGET_SOURCE
#undef main
#pragma GCC diagnostic pop
#ifdef P3_LEGACY_CAPTURE
/* Allows the old ISR to be tested with the same rising/falling stimuli. */
static void capture_arm(void) {
    TIM2->CCER = TIM_CCER_CC3E |
        ((GPIOB->IDR & (1u << 10)) ? TIM_CCER_CC3P : 0u);
}
#endif
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL capture line %d: %s\n",__LINE__,#x); return 1; } } while (0)
static void reset_capture(bool pin_high) {
    memset(&test_tim2, 0, sizeof test_tim2);
    test_b.IDR = pin_high ? 1u << 10 : 0u;
    edge_count=0; overrun=false; collect=true;
    for (unsigned i=0;i<24;++i) { captured[i].us=0; captured[i].high=0; }
    capture_arm();
}
static void inject(P3Edge e, uint32_t flags) {
    test_b.IDR = e.high ? 0u : 1u << 10; /* Physical RX is inverted. */
    test_tim2.CCR3 = e.us;
    test_tim2.CCR4 = e.us; /* Reproduce the board's equal-CCR symptom. */
    test_tim2.SR = flags;
    TIM2_IRQHandler();
    test_tim2.SR = 0; /* Model acknowledged/stale flags before next event. */
}
static size_t reply(unsigned value, unsigned half, P3Edge out[24]) {
    bool previous=true; size_t n=0;
    for (unsigned i=0;i<22;++i) {
        unsigned bit=i<2 ? 1u : i<18 ? (value>>(8-i/2))&1u : 1u;
        bool high=i>=18 ? true : (i&1u) ? bit!=0 : bit==0;
        if (high!=previous) out[n++]=(P3Edge){(uint16_t)(65000+i*half),(uint8_t)high};
        previous=high;
    }
    return n;
}
int main(void) {
    for (unsigned high=0;high<2;++high) {
        reset_capture(high!=0);
        CHECK((test_tim2.CCER & TIM_CCER_CC3E)!=0);
        CHECK((test_tim2.CCER & TIM_CCER_CC4E)==0);
        CHECK(((test_tim2.CCER & TIM_CCER_CC3P)!=0)==(high!=0));
    }
    for (unsigned value=0;value<256;++value) {
        for (unsigned half=375;half<=458;half+=41) {
            P3Edge expected[24], copy[24];
            size_t n=reply(value,half,expected);
            reset_capture(false); /* PB10 LOW: bus idle HIGH. */
            for (size_t i=0;i<n;++i) {
                bool rising=expected[i].high==0;
                CHECK(((test_tim2.CCER & TIM_CCER_CC3P)==0)==rising);
                inject(expected[i],TIM_SR_CC3IF|TIM_SR_CC4IF);
                CHECK(edge_count==i+1); /* One timestamp, never a duplicate. */
                CHECK(captured[i].us==expected[i].us && captured[i].high==expected[i].high);
                CHECK(((test_tim2.CCER & TIM_CCER_CC3P)!=0)==rising);
                CHECK((test_tim2.CCER & TIM_CCER_CC4E)==0);
            }
            CHECK(!overrun);
            for (size_t i=0;i<n;++i) copy[i]=(P3Edge){captured[i].us,captured[i].high};
            uint8_t answer=0;
            CHECK(p3_decode(copy,n,(uint16_t)(copy[n-1].us+2600),&answer));
            CHECK(answer==value);
        }
    }
    reset_capture(false);
    collect=false;
    inject((P3Edge){100,0},TIM_SR_CC3IF);
    CHECK(edge_count==0 && last_activity==100);
    inject((P3Edge){517,1},TIM_SR_CC3IF);
    CHECK(edge_count==0 && last_activity==517);
    reset_capture(false);
    inject((P3Edge){100,0},TIM_SR_CC4IF);
    CHECK(edge_count==0); /* A CH4 flag must not create an edge. */
    inject((P3Edge){100,0},TIM_SR_CC3IF|TIM_SR_CC3OF);
    CHECK(overrun && edge_count==1);
    reset_capture(false);
    test_tim2.SR = TIM_SR_CC3OF | TIM_SR_CC4IF;
    TIM2_IRQHandler();
    CHECK(overrun && edge_count==0);
    /* Register doubles retain the raw write: clear only CC3OF (rc_w0),
     * writing ones to every other SR bit, including another pending flag. */
    CHECK(test_tim2.SR == (UINT32_MAX ^ (uint32_t)TIM_SR_CC3OF));
    reset_capture(false);
    for (unsigned i=0;i<25;++i)
        inject((P3Edge){(uint16_t)(i*417),(uint8_t)(i&1)},TIM_SR_CC3IF);
    CHECK(edge_count==24 && overrun);
    /* Exact failed trace remains invalid; never hide zero-width intervals. */
    const uint16_t stamps[]={49593,50440,51292,52145,52997,53850,54702,55555,56407};
    P3Edge duplicate[18];
    for (unsigned i=0;i<9;++i) {
        duplicate[2*i]=(P3Edge){stamps[i],1};
        duplicate[2*i+1]=(P3Edge){stamps[i],0};
    }
    uint8_t answer=0;
    CHECK(!p3_decode(duplicate,18,60000,&answer));
    /* User's first successful scan, after sequential capture. The supplied
     * timestamps do not include stop time; replay with 2600 us quiet. */
    const uint16_t good_stamps[]={41485,41916,42333,42767,43185,43620,
        44038,44473,44890,45325,45743,46178,46596,47031,47448,47883,48301,48736};
    P3Edge good[18];
    for (unsigned i=0;i<18;++i) good[i]=(P3Edge){good_stamps[i],(uint8_t)(i&1u)};
    CHECK(p3_decode(good,18,(uint16_t)(good_stamps[17]+2600),&answer));
    CHECK(answer==0xff);
    printf("P3 real target ISR/register doubles: %u checks OK; 256 values, wrap, polarity, equal CCRs, overcapture and recorded bad trace\n",checks);
    return 0;
}
