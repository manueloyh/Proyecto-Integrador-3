#include "board.h"
#include "stm32f1xx.h"
#include "dali_protocol.h"
#include <string.h>

ShbBoardDiagnostics shb_board_diagnostics;
static uint8_t uart_rx[512], uart_tx[41];
static volatile uint32_t dma_halves, uart_fault;
static uint32_t consumed;
static volatile bool uart_tx_busy;
static volatile uint16_t capture_time[24];
static volatile uint8_t capture_level[24], captures;
static volatile bool capture_overflow, tx_complete, tx_active;
static uint16_t tx_times[38], tx_end, last_activity;
static unsigned tx_edges;
static volatile unsigned tx_index;
static ShbDaliRx decoder;
static bool port_busy, port_reply, reply_seen;
static uint16_t guard_since, guard_duration;

static uint16_t micros(void) {
    return (uint16_t)TIM2->CNT;
}
static bool elapsed(uint16_t since, uint16_t duration) {
    return (uint16_t)(micros() - since) >= duration;
}
void shb_board_release(void) {
    TIM1->DIER = 0;
    /* Force active = HIGH, including before enabling the alternate function. */
    TIM1->CCMR1 = (5u << 4);
    TIM1->CCER = TIM_CCER_CC1E;
    TIM1->BDTR = TIM_BDTR_MOE;
    tx_active = false;
}
void shb_board_panic(uint32_t reason) {
    __disable_irq();
    shb_board_diagnostics.fault = reason;
    if (RCC->APB2ENR & RCC_APB2ENR_TIM1EN)
        shb_board_release();
    GPIOA->BSRR = GPIO_BSRR_BS8;
    for (;;)
        __WFI();
}
static bool clock_init(void) {
    RCC->CR |= RCC_CR_HSEON;
    for (unsigned n = 0; !(RCC->CR & RCC_CR_HSERDY); ++n)
        if (n == 1000000)
            return false;
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;
    RCC->CFGR = RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_ADCPRE_DIV6;
    RCC->CR |= RCC_CR_PLLON;
    for (unsigned n = 0; !(RCC->CR & RCC_CR_PLLRDY); ++n)
        if (n == 1000000)
            return false;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    for (unsigned n = 0; (RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL; ++n)
        if (n == 1000000)
            return false;
    SystemCoreClockUpdate();
    return SystemCoreClock == 72000000;
}
bool shb_board_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    GPIOA->BSRR = GPIO_BSRR_BS8;
    GPIOA->CRH = (GPIOA->CRH & ~15u) | 3u; /* PA8 push-pull high before clocks. */
    if (!clock_init())
        return false;
    NVIC_SetPriorityGrouping(3); /* Four preemption bits on F103. */
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN | RCC_APB2ENR_ADC1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN | RCC_APB1ENR_USART2EN;
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;
    TIM1->PSC = 71;
    TIM1->ARR = 0xffff;
    TIM1->EGR = TIM_EGR_UG;
    shb_board_release();
    TIM1->CR1 = TIM_CR1_CEN;
    GPIOA->CRH = (GPIOA->CRH & ~15u) | 11u;
    /* TIM2 partial remap 2: CH3 PB10, CH4 PB11. CH4 internally maps TI3. */
    AFIO->MAPR = (AFIO->MAPR & ~AFIO_MAPR_TIM2_REMAP) | (2u << 8);
    GPIOB->CRH = (GPIOB->CRH & ~(15u << 8)) | (4u << 8);
    TIM2->PSC = 71;
    TIM2->ARR = 0xffff;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->CCMR2 = 1u | (2u << 8);
    TIM2->CCER = TIM_CCER_CC3E | TIM_CCER_CC4E | TIM_CCER_CC4P;
    TIM2->DIER = TIM_DIER_CC3IE | TIM_DIER_CC4IE;
    TIM2->CR1 = TIM_CR1_CEN;
    NVIC_SetPriority(TIM1_CC_IRQn, 5);
    NVIC_EnableIRQ(TIM1_CC_IRQn);
    NVIC_SetPriority(TIM2_IRQn, 6);
    NVIC_EnableIRQ(TIM2_IRQn);
    /* PA0/PA4 floating digital (external pulls); PA1 analog. PA2 UART TX. */
    GPIOA->CRL = (GPIOA->CRL & ~0xfffffu) | 4u | (11u << 8) | (4u << 12) | (4u << 16);
    ADC1->SMPR2 = 7u << 3;
    ADC1->SQR1 = 0;
    ADC1->SQR3 = 1;
    ADC1->CR2 = ADC_CR2_ADON;
    for (volatile unsigned i = 0; i < 1000; ++i) {
    }
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    for (unsigned n = 0; ADC1->CR2 & ADC_CR2_RSTCAL; ++n)
        if (n == 100000)
            return false;
    ADC1->CR2 |= ADC_CR2_CAL;
    for (unsigned n = 0; ADC1->CR2 & ADC_CR2_CAL; ++n)
        if (n == 100000)
            return false;
    USART2->BRR = 36000000u / 115200u;
    USART2->CR3 = USART_CR3_DMAR | USART_CR3_DMAT | USART_CR3_EIE;
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_PEIE;
    DMA1_Channel6->CPAR = (uint32_t)&USART2->DR;
    DMA1_Channel6->CMAR = (uint32_t)uart_rx;
    DMA1_Channel6->CNDTR = sizeof(uart_rx);
    DMA1_Channel6->CCR =
        DMA_CCR_MINC | DMA_CCR_CIRC | DMA_CCR_HTIE | DMA_CCR_TCIE | DMA_CCR_TEIE | DMA_CCR_EN;
    DMA1_Channel7->CPAR = (uint32_t)&USART2->DR;
    DMA1_Channel7->CMAR = (uint32_t)uart_tx;
    NVIC_SetPriority(USART2_IRQn, 7);
    NVIC_EnableIRQ(USART2_IRQn);
    NVIC_SetPriority(DMA1_Channel6_IRQn, 8);
    NVIC_EnableIRQ(DMA1_Channel6_IRQn);
    NVIC_SetPriority(DMA1_Channel7_IRQn, 9);
    NVIC_EnableIRQ(DMA1_Channel7_IRQn);
    last_activity = micros();
    guard_since = micros();
    return true;
}
bool shb_board_sample(uint16_t *adc, bool switches[2]) {
    switches[0] = (GPIOA->IDR & GPIO_IDR_IDR0) != 0;
    switches[1] = (GPIOA->IDR & GPIO_IDR_IDR4) != 0;
    ADC1->CR2 |= ADC_CR2_ADON;
    for (unsigned n = 0; !(ADC1->SR & ADC_SR_EOC); ++n)
        if (n == 10000)
            return false;
    *adc = (uint16_t)ADC1->DR;
    return true;
}
static void capture(uint16_t timestamp, uint8_t level) {
    last_activity = timestamp;
    if (tx_active)
        return;
    if (captures < 24) {
        capture_time[captures] = timestamp;
        capture_level[captures++] = level;
    } else
        capture_overflow = true;
}
void TIM2_IRQHandler(void) {
    uint32_t status = TIM2->SR;
    if (status & (TIM_SR_CC3OF | TIM_SR_CC4OF)) {
        capture_overflow = true;
        TIM2->SR = ~(TIM_SR_CC3OF | TIM_SR_CC4OF);
    }
    bool rising = (status & TIM_SR_CC3IF) != 0, falling = (status & TIM_SR_CC4IF) != 0;
    /* Reading CCR clears its flag; never clear a new capture by writing old SR. */
    uint16_t a = rising ? (uint16_t)TIM2->CCR3 : 0;
    uint16_t b = falling ? (uint16_t)TIM2->CCR4 : 0;
    if (rising && falling) {
        if ((int16_t)(a - b) < 0) {
            capture(a, 0);
            capture(b, 1);
        } else {
            capture(b, 1);
            capture(a, 0);
        }
    } else if (rising)
        capture(a, 0);
    else if (falling)
        capture(b, 1);
}
void TIM1_CC_IRQHandler(void) {
    TIM1->SR = ~TIM_SR_CC1IF;
    ++tx_index;
    if (tx_index < tx_edges) {
        uint16_t next = tx_times[tx_index];
        if ((int16_t)(next - (uint16_t)TIM1->CNT) < 30) {
            ++shb_board_diagnostics.late_compares;
            capture_overflow = true;
            shb_board_release();
            tx_complete = true;
            return;
        }
        TIM1->CCR1 = next;
    } else {
        TIM1->DIER = 0;
        tx_complete = true;
    }
}
static bool bus_start(void *ctx, const uint8_t frame[2], bool response, uint32_t now) {
    (void)ctx;
    (void)now;
    if (!SHB_BENCH_APPROVED || !shb_dali_timing_valid(&shb_board_timing) || port_busy ||
        !elapsed(guard_since, guard_duration) ||
        !elapsed(last_activity, shb_board_timing.quiet_us) || (GPIOB->IDR & GPIO_IDR_IDR10))
        return false;
    if (!shb_dali_rx_init(&decoder, shb_board_timing.receive))
        return false;
    uint8_t halves[38];
    shb_dali_halves(frame, halves);
    bool previous = true;
    tx_edges = 0;
    for (unsigned i = 0; i < 38; ++i) {
        if (halves[i] != previous)
            tx_times[tx_edges++] = (uint16_t)((i * 1250u + 1) / 3);
        previous = halves[i] != 0;
    }
    __disable_irq();
    captures = 0;
    capture_overflow = false;
    /* Snapshot running timer phase immediately before arming, excluding build
     * time above. Validate the remaining sub-microsecond phase offset on bench. */
    uint16_t start = (uint16_t)(TIM1->CNT + 100);
    tx_end = (uint16_t)(micros() + 100 + shb_board_timing.forward_end_us);
    for (unsigned i = 0; i < tx_edges; ++i)
        tx_times[i] = (uint16_t)(tx_times[i] + start);
    tx_index = 0;
    tx_complete = false;
    tx_active = true;
    TIM1->CCMR1 = 3u << 4;
    TIM1->CCR1 = tx_times[0];
    TIM1->SR = ~TIM_SR_CC1IF;
    TIM1->DIER = TIM_DIER_CC1IE;
    __enable_irq();
    port_busy = true;
    port_reply = response;
    reply_seen = false;
    return true;
}
static ShbBusPoll end_transaction(ShbBusPoll result) {
    shb_board_release();
    port_busy = false;
    guard_since = micros();
    guard_duration =
        port_reply ? shb_board_timing.backward_guard_us : shb_board_timing.forward_guard_us;
    return result;
}
static ShbBusPoll bus_poll(void *ctx, uint32_t now, uint8_t *answer) {
    (void)ctx;
    (void)now;
    if (!port_busy)
        return SHB_BUS_ERROR;
    if (capture_overflow) {
        ++shb_board_diagnostics.rx_errors;
        return end_transaction(SHB_BUS_ERROR);
    }
    if (!tx_complete) {
        if ((int16_t)(micros() - tx_end) > 1000)
            return end_transaction(SHB_BUS_ERROR);
        return SHB_BUS_BUSY;
    }
    if ((int16_t)(micros() - tx_end) < 0)
        return SHB_BUS_BUSY;
    tx_active = false;
    if (!port_reply)
        return end_transaction(SHB_BUS_DONE);
    uint8_t n;
    __disable_irq();
    n = captures;
    __enable_irq();
    static uint8_t processed;
    if (!reply_seen)
        processed = 0;
    while (processed < n) {
        uint16_t timestamp = capture_time[processed];
        bool level = capture_level[processed] != 0;
        if (!reply_seen) {
            uint16_t delta = (uint16_t)(timestamp - tx_end);
            if (level || delta < shb_board_timing.reply_start_min_us ||
                delta > shb_board_timing.reply_start_max_us)
                return end_transaction(SHB_BUS_ERROR);
            reply_seen = true;
        }
        shb_dali_rx_edge(&decoder, timestamp, level);
        ++processed;
    }
    if (decoder.invalid)
        return end_transaction(SHB_BUS_ERROR);
    if (reply_seen && shb_dali_rx_finish(&decoder, micros(), answer))
        return end_transaction(SHB_BUS_DONE);
    if (elapsed(tx_end, shb_board_timing.reply_end_us))
        return end_transaction(reply_seen ? SHB_BUS_ERROR : SHB_BUS_SILENT);
    return SHB_BUS_BUSY;
}
ShbDaliPort shb_board_dali_port(void) {
    return (ShbDaliPort){0, bus_start, bus_poll};
}
void shb_board_bus_lost(void) {
    capture_overflow = true;
}
void DMA1_Channel6_IRQHandler(void) {
    uint32_t flags = DMA1->ISR;
    if (flags & DMA_ISR_TEIF6)
        uart_fault = 1;
    bool ht = (flags & DMA_ISR_HTIF6) != 0, tc = (flags & DMA_ISR_TCIF6) != 0;
    if (ht && tc)
        uart_fault = 1; /* Lost service guarantee; do not guess wraps. */
    if (ht)
        ++dma_halves;
    if (tc)
        ++dma_halves;
    DMA1->IFCR = DMA_IFCR_CGIF6;
}
void DMA1_Channel7_IRQHandler(void) {
    if (DMA1->ISR & DMA_ISR_TEIF7)
        uart_fault = 1;
    DMA1->IFCR = DMA_IFCR_CGIF7;
    DMA1_Channel7->CCR = 0;
    uart_tx_busy = false;
}
void USART2_IRQHandler(void) {
    volatile uint32_t status = USART2->SR, data = USART2->DR;
    (void)data;
    if (status & (USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) {
        uart_fault = 1;
        ++shb_board_diagnostics.uart_errors;
    }
}
bool shb_board_uart_read(uint8_t *out, unsigned capacity, unsigned *count) {
    *count = 0;
    __disable_irq();
    uint32_t halves = dma_halves;
    uint32_t remaining = DMA1_Channel6->CNDTR;
    bool fault = uart_fault || (DMA1->ISR & (DMA_ISR_HTIF6 | DMA_ISR_TCIF6));
    __enable_irq();
    uint32_t position = (512u - remaining) % 512u;
    bool phase = ((position / 256u) & 1u) == (halves & 1u);
    uint32_t produced = halves * 256u + position % 256u;
    if (fault || !phase || produced - consumed >= 512) {
        ++shb_board_diagnostics.uart_overruns;
        __disable_irq();
        DMA1_Channel6->CCR &= ~DMA_CCR_EN;
        DMA1_Channel6->CNDTR = 512;
        DMA1->IFCR = DMA_IFCR_CGIF6;
        dma_halves = consumed = uart_fault = 0;
        DMA1_Channel6->CCR |= DMA_CCR_EN;
        __enable_irq();
        return false;
    }
    while (consumed != produced && *count < capacity)
        out[(*count)++] = uart_rx[(consumed++) % 512u];
    return true;
}
void shb_board_uart_lost(void) {
    uart_fault = 1;
}
bool shb_board_uart_write(const uint8_t *bytes, unsigned count) {
    if (!count || count > sizeof(uart_tx) || uart_tx_busy || !(USART2->SR & USART_SR_TC))
        return false;
    memcpy(uart_tx, bytes, count);
    uart_tx_busy = true;
    DMA1_Channel7->CNDTR = count;
    DMA1_Channel7->CCR = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_TCIE | DMA_CCR_TEIE | DMA_CCR_EN;
    return true;
}
