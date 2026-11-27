#include "p3.h"
#include "stm32f1xx.h"
#include "p3_local.h"
#include "../../board_profile.h"
#ifdef P3_LOCAL_APP
#include "p3_adc.h"
#endif
/* Standalone STM32F103x8 bench target, HSE 8 MHz. No RTOS, UART or KNX.
 * TIM1_UP -> DMA1 channel 5 -> GPIOA BSRR, 38 normal-mode transfers.
 * DMA completes all stop levels even during a CPU debug halt (timer unfrozen).
 * TIM2 CH3/TI3 (PB10) timestamps RX; its ISR alternates edge polarity.
 * CH4 stays disabled: this board returned identical CCR3/CCR4 in dual capture.
 * Bench deliberately stays awake, including idle/fault waits: WFI can gate
 * debug clocks on F1 without DBG_SLEEP, blocking SWD attach after power-up.
 * Timer/DMA timing is independent of these active waits. No low-power test. */
volatile P3Mailbox g_p3 __attribute__((section(".p3_mailbox"), used)) = {
    .magic = P3_MAGIC, .version = 1, .state = P3_BOOT
};
static volatile uint32_t milliseconds;
static volatile uint16_t last_activity;
static volatile unsigned edge_count;
static volatile bool collect, overrun;
static volatile P3Edge captured[24];
static uint32_t tx_words[P3_FRAME_HALVES];
#ifdef P3_LOCAL_APP
/* External pull-ups on J1/PA0 and J2/PA1 via JP1 and JP3. */
static volatile bool local_sampling;
#endif
void SysTick_Handler(void) {
    ++milliseconds;
#ifdef P3_LOCAL_APP
    if (local_sampling) p3_adc_tick(&g_p3_pot, milliseconds);
    if (local_sampling && milliseconds%5u==0) {
        uint32_t pins = GPIOA->IDR;
        p3_local_sample(&g_p3_local[SHB_SWITCH_J1_CHANNEL], milliseconds, (pins & (1u << 0)) == 0);
        p3_local_sample(&g_p3_local[SHB_SWITCH_J2_CHANNEL], milliseconds, (pins & (1u << 1)) == 0);
    }
#endif
}
static uint32_t now_ms(void *context) { (void)context; return milliseconds; }
static uint16_t now_us(void) { return (uint16_t)TIM2->CNT; }
static bool wait_ms(void *context, uint32_t duration) {
    (void)context;
    uint32_t started = milliseconds;
    while (milliseconds - started < duration) __NOP();
    return true;
}
static void release(void) {
    TIM1->DIER = 0;
    TIM1->CR1 = 0;
    DMA1_Channel5->CCR = 0;
    GPIOA->BSRR = 1u << 8;
    collect = false;
}
static void fault(void) {
    __disable_irq();
    release();
    g_p3.state = P3_FAILED;
    g_p3.result = P3_IO_ERROR;
    for (;;) __NOP();
}
void HardFault_Handler(void) { fault(); }
void MemManage_Handler(void) { fault(); }
void BusFault_Handler(void) { fault(); }
void UsageFault_Handler(void) { fault(); }
/* Caller keeps IRQs masked when rearming a receive window. Hardware capture
 * timestamps edges; polarity changes in the ISR, never using a software tick. */
static void capture_arm(void) {
    TIM2->CCER = 0; /* Polarity selection is changed with capture disabled. */
    TIM2->SR = 0;
    NVIC_ClearPendingIRQ(TIM2_IRQn);
    TIM2->CCER = TIM_CCER_CC3E |
        ((GPIOB->IDR & (1u << 10)) ? TIM_CCER_CC3P : 0u);
}
static bool board_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN |
                    RCC_APB2ENR_IOPCEN | RCC_APB2ENR_AFIOEN;
    GPIOA->BSRR = 1u << 8;
    GPIOA->CRH = (GPIOA->CRH & ~15u) | 2u; /* GPIO output HIGH first. */
    RCC->CR |= RCC_CR_HSEON;
    unsigned tries;
    for (tries = 0; !(RCC->CR & RCC_CR_HSERDY); ++tries)
        if (tries == 1000000) return false;
    /* HSE directly, all buses at 8 MHz, no PLL or ADC assumptions. */
    RCC->CFGR = RCC_CFGR_SW_HSE;
    for (tries = 0; (RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE; ++tries)
        if (tries == 1000000) return false;
    SystemCoreClockUpdate();
    if (SystemCoreClock != 8000000u) return false;
    if (SysTick_Config(8000u)) return false;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;
    /* Keep these timers running while CPU is halted, so DMA releases PA8. */
    DBGMCU->CR &= ~(DBGMCU_CR_DBG_TIM1_STOP | DBGMCU_CR_DBG_TIM2_STOP);
    TIM1->PSC = 7;
    TIM1->ARR = 416; /* 417 us, +0.08% relative to 416.667 us nominal. */
    TIM1->EGR = TIM_EGR_UG;
    TIM2->PSC = 7;
    TIM2->ARR = 0xffff;
    TIM2->EGR = TIM_EGR_UG;
    /* Keep full SWJ (JTAG + SWD), as in the working Obligatorio project.
     * Partial remap 2 puts CH3 on PB10, without using JTAG pins. */
    /* SWJ_CFG is write-only: never propagate its undefined readback. */
    AFIO->MAPR = (AFIO->MAPR & ~(AFIO_MAPR_TIM2_REMAP | AFIO_MAPR_SWJ_CFG)) |
                 AFIO_MAPR_TIM2_REMAP_PARTIALREMAP2 | AFIO_MAPR_SWJ_CFG_RESET;
    GPIOB->BSRR = 1u << 10;
    GPIOB->CRH = (GPIOB->CRH & ~(15u << 8)) | (8u << 8); /* RX pull-up. */
    TIM2->CCMR2 = TIM_CCMR2_CC3S_0; /* CH3 direct TI3 only; CH4 disabled. */
    capture_arm();
    TIM2->DIER = TIM_DIER_CC3IE;
    TIM2->CR1 = TIM_CR1_CEN;
    NVIC_SetPriority(TIM2_IRQn, 0);
    NVIC_EnableIRQ(TIM2_IRQn);
    GPIOC->BSRR = 1u << 13;
    GPIOC->CRH = (GPIOC->CRH & ~(15u << 20)) | (2u << 20);
    last_activity = now_us();
    g_p3.clock_hz = SystemCoreClock;
    g_p3.device_id = DBGMCU->IDCODE;
    g_p3.flash_kib = *(volatile uint16_t *)0x1ffff7e0u;
    return true;
}
static void edge(uint16_t us, uint8_t bus_high) {
    last_activity = us;
    if (!collect) return;
    if (edge_count >= 24) { overrun = true; return; }
    captured[edge_count].us = us;
    captured[edge_count].high = bus_high;
    ++edge_count; /* Publish data after storing the complete edge. */
}
void TIM2_IRQHandler(void) {
    uint32_t status = TIM2->SR;
    if (status & TIM_SR_CC3OF) {
        overrun = true;
        /* SR is 32-bit; CMSIS UL masks are 64-bit on an LP64 test host. */
        TIM2->SR = ~(uint32_t)TIM_SR_CC3OF;
    }
    if (!(status & TIM_SR_CC3IF)) return;
    uint16_t stamp = (uint16_t)TIM2->CCR3; /* Read acknowledges capture flag. */
    uint32_t polarity = TIM2->CCER & TIM_CCER_CC3P;
    TIM2->CCER = 0;
    TIM2->CCER = TIM_CCER_CC3E | (polarity ^ TIM_CCER_CC3P);
    /* PB10 falling -> bus HIGH; PB10 rising -> bus LOW. */
    edge(stamp, polarity ? 1u : 0u);
}
static P3Wire exchange(void *context, uint16_t word, bool response, uint8_t *answer) {
    (void)context;
    uint32_t started = milliseconds;
    /* One master only. Require an idle PB10 LOW and 12 ms without edges. */
    while ((GPIOB->IDR & (1u << 10)) || (uint16_t)(now_us() - last_activity) < 12000) {
        if (milliseconds - started >= 50) return P3_TRANSPORT_ERROR;
    }
    release();
    p3_encode(word, tx_words);
    __disable_irq();
    edge_count = 0;
    overrun = false;
    __enable_irq();
    DMA1->IFCR = DMA_IFCR_CGIF5;
    DMA1_Channel5->CPAR = (uint32_t)&GPIOA->BSRR;
    DMA1_Channel5->CMAR = (uint32_t)tx_words;
    DMA1_Channel5->CNDTR = P3_FRAME_HALVES;
    DMA1_Channel5->CCR = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_MSIZE_1 |
                        DMA_CCR_PSIZE_1 | DMA_CCR_PL_1 | DMA_CCR_EN;
    TIM1->CNT = 0;
    TIM1->SR = 0;
    uint16_t scheduled_end = (uint16_t)(now_us() + (P3_FRAME_HALVES + 1u) * 417u);
    TIM1->DIER = TIM_DIER_UDE;
    TIM1->CR1 = TIM_CR1_CEN;
    P3Wire result = P3_SILENT;
    while (!(DMA1->ISR & DMA_ISR_TCIF5)) {
        if ((DMA1->ISR & DMA_ISR_TEIF5) || milliseconds - started >= 80) {
            ++g_p3.dma_errors;
            result = P3_TRANSPORT_ERROR;
            goto done;
        }
    }
    /* Last transfer is HIGH; allow its full final half-bit to finish. */
    while ((int16_t)(now_us() - scheduled_end) < 0) { }
    TIM1->DIER = 0;
    TIM1->CR1 = 0;
    DMA1_Channel5->CCR = 0;
    if (!response) goto done;
    uint16_t forward_end = now_us();
    __disable_irq();
    edge_count = 0;
    overrun = false;
    capture_arm(); /* Drop TX echo flags and select the next physical edge. */
    collect = true;
    __enable_irq();
    while ((uint16_t)(now_us() - forward_end) < 24000u) {
        if (overrun) { result = P3_CORRUPT; break; }
        unsigned count = edge_count;
        if (count) {
            uint16_t first = (uint16_t)(captured[0].us - forward_end);
            /* Bench envelope includes legacy settling-time conventions. It is
             * deliberately not a conformity test. Record actual timing in P3. */
            if (first < 1000 || first > 11000) { result = P3_CORRUPT; break; }
            if (count >= 2 && (uint16_t)(now_us() - captured[count - 1].us) >= 2500) {
                P3Edge copy[24];
                __disable_irq();
                count = edge_count;
                for (unsigned i = 0; i < count; ++i) {
                    copy[i].us = captured[i].us;
                    copy[i].high = captured[i].high;
                }
                bool lost = overrun;
                __enable_irq();
                result = !lost && p3_decode(copy, count, now_us(), answer) ?
                         P3_ANSWER : P3_CORRUPT;
                break;
            }
        }
    }
    if (result == P3_SILENT && edge_count) result = P3_CORRUPT;
done:
    release();
    if (result == P3_CORRUPT) ++g_p3.rx_errors;
    /* Adjacent INITIALISE/RANDOMISE start about 55 ms apart (<100 ms),
     * with >=12 ms guard even after the latest permitted backward reply. */
    while (milliseconds - started < 55) { }
    return result;
}
/* Debugger breakpoint hook: called only after release and terminal state. */
__attribute__((noinline)) void p3_operation_finished(void) { __NOP(); }
#ifdef P3_LOCAL_APP
static void run_local(P3Port port) {
    for (unsigned i=0; i<P3_LOCAL_CHANNELS; ++i) {
        p3_local_init(&g_p3_local[i], milliseconds, i);
        g_p3_local[i].fade_code=P3_LOCAL_FADE_CODE;
    }
    p3_pot_init(&g_p3_pot, P3_POT_DEFAULT_MIN, P3_POT_DEFAULT_MAX, P3_POT_DEFAULT_REVERSED);
    g_p3.state=P3_BUSY; /* exclusive local ownership; GDB bench requests blocked */
    /* PA0/PA1 are floating inputs with the board pull-ups selected by JP1/JP3. */
    GPIOA->CRL = (GPIOA->CRL & ~0xffu) | 0x44u;
    p3_adc_init(milliseconds);
    local_sampling=true;
    bool stopped_hook=false;
    for (;;) {
        p3_local_service(g_p3_local, port, &g_p3);
        g_p3.result=P3_OK;
        bool all_stopped=true;
        bool lit=false;
        for (unsigned i=0; i<P3_LOCAL_CHANNELS; ++i) {
            volatile P3Local *channel=&g_p3_local[i];
            if (channel->last_result!=P3_OK) g_p3.result=channel->last_result;
            all_stopped=all_stopped && channel->phase==LOCAL_STOPPED;
            lit=lit || (channel->phase==LOCAL_ACTIVE && channel->actual>0 && channel->actual<255);
        }
        g_p3.command=0;
        release();
        if (lit) GPIOC->BRR=1u<<13; else GPIOC->BSRR=1u<<13;
        if (all_stopped && !stopped_hook) {
            stopped_hook=true;
            p3_operation_finished();
        }
        __NOP();
    }
}
#endif
int main(void) {
    if (!board_init()) {
        GPIOA->BSRR = 1u << 8;
        g_p3.state = P3_CLOCK_FAULT;
        g_p3.result = P3_IO_ERROR;
        for (;;) __NOP();
    }
    P3Port port = {0, exchange, now_ms, wait_ms};
#ifdef P3_LOCAL_APP
    run_local(port);
#else
    g_p3.state = P3_WAITING;
#endif
    for (;;) {
        uint32_t command = g_p3.command;
        if (command) {
            g_p3.command = 0;
            g_p3.state = P3_BUSY;
            ++g_p3.run_id;
            g_p3.result = P3_NOT_RUN;
            GPIOC->BRR = 1u << 13;
            P3Result result = P3_BAD_COMMAND;
            if ((command & 0xffff0000u) == P3_COMMAND_BASE)
                result = p3_execute(port, &g_p3, command & 0xffffu);
            release();
            g_p3.command = 0; /* No queued/replayed operation while busy. */
            g_p3.result = result;
            __DMB();
            g_p3.state = result == P3_OK ? P3_DONE : P3_FAILED;
            p3_operation_finished();
        }
        bool led_on = g_p3.state == P3_DONE ||
            (milliseconds % (g_p3.state == P3_FAILED ? 250u : 1000u)) < 100;
        if (led_on) GPIOC->BRR = 1u << 13; else GPIOC->BSRR = 1u << 13;
        __NOP();
    }
}
