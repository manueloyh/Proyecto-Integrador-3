#include "host_pa3.h"
#include "bridge_wire.h"
#include "stm32f1xx.h"
#include "irq_priority.h"
#include <string.h>

/* PA3 is USART2_RX, not its hardware half-duplex TX pin. TX therefore uses
 * TIM3_UP/DMA1_CH3 -> PA3 BSRR, with open drain. TIM1/2 and ADC are independent.
 * USART2 and DMA IRQs only move bounded data; neither calls FreeRTOS APIs. */
#define PA3 (1u << 3)
#define RX_SIZE 128u
#define REPLY_BYTES SHB_BRIDGE_FRAME
static volatile uint8_t rx_data[RX_SIZE];
static volatile unsigned rx_read,rx_write;
static volatile bool rx_fault;
static uint32_t tx_words[REPLY_BYTES * 10u];
static uint32_t received_ms,tx_started;
static bool waiting;
static ShbBridgeFrame pending;
static ShbBridgeParser parser;
volatile ShbPa3Status g_shb_pa3;
ShbHostControl g_shb_host;

static void receive_mode(void) {
    TIM3->DIER = 0; TIM3->CR1 = 0; DMA1_Channel3->CCR = 0;
    GPIOA->BSRR = PA3;
    GPIOA->CRL = (GPIOA->CRL & ~(15u << 12)) | (8u << 12);
    (void)USART2->SR; (void)USART2->DR;
    USART2->CR1 = USART_CR1_UE | USART_CR1_RE | USART_CR1_RXNEIE;
    g_shb_pa3.tx_busy = 0;
}
void shb_pa3_stop(void) {
    shb_control_abort(&g_shb_host,SHB_HOST_DISCONNECTED);
    TIM3->DIER = 0; TIM3->CR1 = 0; DMA1_Channel3->CCR = 0;
    USART2->CR1 = 0;
    GPIOA->BSRR = PA3;
    GPIOA->CRL = (GPIOA->CRL & ~(15u << 12)) | (8u << 12);
    g_shb_pa3.tx_busy = 0;
    waiting = false;
}
bool shb_pa3_init(uint32_t clock_hz) {
    if (clock_hz != 8000000u) return false;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN | RCC_APB1ENR_TIM3EN;
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;
    DBGMCU->CR &= ~DBGMCU_CR_DBG_TIM3_STOP;
    USART2->CR1 = USART2->CR2 = USART2->CR3 = 0;
    USART2->BRR = 208; /* 8 MHz / 208 = 38461.5 baud, +0.16% from 38400. */
    TIM3->PSC = 0; TIM3->ARR = 207; TIM3->EGR = TIM_EGR_UG;
    DMA1->IFCR = DMA_IFCR_CGIF3;
    rx_read = rx_write = 0; rx_fault = waiting = false;
    memset(&parser,0,sizeof(parser));
    g_shb_pa3 = (ShbPa3Status){.version=1};
    shb_control_init(&g_shb_host);
    receive_mode();
    shb_nvic_set_priority(USART2_IRQn,SHB_IRQ_PA3_UART_PRIORITY); NVIC_EnableIRQ(USART2_IRQn);
    shb_nvic_set_priority(DMA1_Channel3_IRQn,SHB_IRQ_PA3_DMA_PRIORITY); NVIC_EnableIRQ(DMA1_Channel3_IRQn);
    return true;
}
void USART2_IRQHandler(void) {
    uint32_t status = USART2->SR;
    uint8_t byte = (uint8_t)USART2->DR;
    if (status & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) {
        ++g_shb_pa3.rx_errors; rx_fault = true; return;
    }
    if (!(status & USART_SR_RXNE)) return;
    ++g_shb_pa3.rx_bytes;
    unsigned next = (rx_write + 1u) & (RX_SIZE - 1u);
    if (next == rx_read) { ++g_shb_pa3.rx_errors; rx_fault = true; return; }
    rx_data[rx_write] = byte; rx_write = next;
}
void DMA1_Channel3_IRQHandler(void) {
    uint32_t status = DMA1->ISR;
    if (!(status & (DMA_ISR_TCIF3 | DMA_ISR_TEIF3))) return;
    DMA1->IFCR = DMA_IFCR_CGIF3;
    if (!g_shb_pa3.tx_busy) return;
    if ((status & DMA_ISR_TEIF3) || DMA1_Channel3->CNDTR != 0) {
        ++g_shb_pa3.tx_errors; shb_control_abort(&g_shb_host,SHB_HOST_TX_UNCERTAIN);
    }
    else ++g_shb_pa3.tx_frames;
    receive_mode();
}
static void store32(uint8_t *out,uint32_t value) {
    for (unsigned i=0;i<4;++i) out[i]=(uint8_t)(value>>(8u*i));
}
static void transmit(uint32_t now,uint32_t clock,uint32_t ready,uint32_t online) {
    ShbBridgeFrame response = {.operation=0x82,.sequence=pending.sequence,
        .session=pending.session,.length=32};
    memcpy(response.payload,"STM1",4);
    const uint32_t values[]={clock,ready,online,g_shb_pa3.rx_errors,g_shb_pa3.tx_errors,
                             g_shb_pa3.rx_frames,g_shb_pa3.tx_frames};
    for (unsigned i=0;i<7;++i) store32(response.payload+4+4*i,values[i]);
    if(pending.operation==3) shb_control_exchange(&g_shb_host,&pending,now,&response);
    uint8_t encoded[SHB_BRIDGE_FRAME];
    size_t length=shb_bridge_encode(&response,encoded);
    if (!length || length>REPLY_BYTES) { ++g_shb_pa3.tx_errors; return; }
    unsigned index=0;
    for (size_t i=0;i<length;++i) {
        tx_words[index++]=PA3<<16; /* Start LOW. */
        for (unsigned bit=0;bit<8;++bit)
            tx_words[index++]=(encoded[i]&(1u<<bit))?PA3:(PA3<<16);
        tx_words[index++]=PA3; /* Stop HIGH, retained after DMA completes. */
    }
    __disable_irq();
    USART2->CR1=USART_CR1_UE; /* Disable RX during our own transmission. */
    rx_read=rx_write;
    GPIOA->BSRR=PA3;
    GPIOA->CRL=(GPIOA->CRL & ~(15u<<12)) | (6u<<12); /* 2 MHz GPIO open drain. */
    TIM3->DIER=0; TIM3->CR1=0; TIM3->CNT=0; TIM3->EGR=TIM_EGR_UG; TIM3->SR=0;
    DMA1_Channel3->CCR=0; DMA1->IFCR=DMA_IFCR_CGIF3;
    DMA1_Channel3->CPAR=(uint32_t)(uintptr_t)&GPIOA->BSRR;
    DMA1_Channel3->CMAR=(uint32_t)(uintptr_t)tx_words;
    DMA1_Channel3->CNDTR=index;
    DMA1_Channel3->CCR=DMA_CCR_DIR|DMA_CCR_MINC|DMA_CCR_MSIZE_1|DMA_CCR_PSIZE_1|
        DMA_CCR_PL_0|DMA_CCR_TCIE|DMA_CCR_TEIE|DMA_CCR_EN;
    tx_started=now; g_shb_pa3.tx_busy=1;
    TIM3->DIER=TIM_DIER_UDE; TIM3->CR1=TIM_CR1_CEN;
    __enable_irq();
}
void shb_pa3_poll(uint32_t now,uint32_t clock,uint32_t ready,uint32_t online) {
    shb_control_tick(&g_shb_host,now,g_shb_host.status);
    if (g_shb_pa3.tx_busy) {
        if (now-tx_started>=80u) {
            __disable_irq(); receive_mode(); __enable_irq();
            ++g_shb_pa3.tx_errors; shb_control_abort(&g_shb_host,SHB_HOST_TX_UNCERTAIN);
        }
        return;
    }
    if (rx_fault) {
        __disable_irq(); rx_read=rx_write; rx_fault=false; __enable_irq();
        parser.used=0; waiting=false;
        shb_control_abort(&g_shb_host,SHB_HOST_BAD_REQUEST);
        return;
    }
    if (waiting) {
        if (now-received_ms>=10u) { waiting=false; transmit(now,clock,ready,online); }
        return;
    }
    for (unsigned quota=0;quota<RX_SIZE && rx_read!=rx_write;++quota) {
        uint8_t byte=rx_data[rx_read]; rx_read=(rx_read+1u)&(RX_SIZE-1u);
        ShbBridgeFrame frame;
        if (!shb_bridge_feed(&parser,byte,now,&frame)) continue;
        ++g_shb_pa3.rx_frames;
        if (!frame.session || !((frame.operation==2 && frame.length==0) || (frame.operation==3 && frame.length<=SHB_KVT_FRAME))) {
            ++g_shb_pa3.invalid_frames; continue;
        }
        pending=frame; waiting=true; received_ms=now;
        g_shb_pa3.last_sequence=frame.sequence; g_shb_pa3.last_nonce=frame.session;
        break;
    }
}
