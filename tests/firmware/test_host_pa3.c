#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stm32f1xx.h"
static RCC_TypeDef test_rcc;
static GPIO_TypeDef test_a;
static TIM_TypeDef test_tim3;
static USART_TypeDef test_usart2;
static DMA_TypeDef test_dma;
static DMA_Channel_TypeDef test_ch3;
static DBGMCU_TypeDef test_debug;
static NVIC_Type test_nvic;
#undef NVIC
#define NVIC (&test_nvic)
#undef RCC
#undef GPIOA
#undef TIM3
#undef USART2
#undef DMA1
#undef DMA1_Channel3
#undef DBGMCU
#define RCC (&test_rcc)
#define GPIOA (&test_a)
#define TIM3 (&test_tim3)
#define USART2 (&test_usart2)
#define DMA1 (&test_dma)
#define DMA1_Channel3 (&test_ch3)
#define DBGMCU (&test_debug)
#undef NVIC_SetPriority
#undef NVIC_EnableIRQ
#undef __disable_irq
#undef __enable_irq
#define NVIC_SetPriority(irq,p) ((void)(irq),(void)(p))
#define NVIC_EnableIRQ(irq) ((void)(irq))
#define __disable_irq() ((void)0)
#define __enable_irq() ((void)0)
#include "../../firmware/stm32/Platform/STM32F103/host_pa3.c"
static unsigned checks;
#define CHECK(x) do { ++checks;if(!(x)){printf("PA3 line %u\n",__LINE__);exit(1);} }while(0)
static void input(const uint8_t *bytes,size_t length) {
    for (size_t i=0;i<length;++i) {
        USART2->SR=USART_SR_RXNE; USART2->DR=bytes[i]; USART2_IRQHandler(); USART2->SR=0;
    }
}
static size_t request(uint8_t *bytes,uint8_t operation,uint32_t nonce) {
    ShbBridgeFrame frame={.operation=operation,.sequence=0xffffffffu,.session=nonce,.length=0};
    return shb_bridge_encode(&frame,bytes);
}
int main(void) {
    CHECK(!shb_pa3_init(72000000));
    CHECK(shb_pa3_init(8000000)); CHECK(USART2->BRR==208);
    CHECK(NVIC->IP[DMA1_Channel3_IRQn]==0xc0);
    CHECK(NVIC->IP[USART2_IRQn]==0xe0);
    uint8_t bytes[SHB_BRIDGE_FRAME];size_t length=request(bytes,2,0x12345678);
    input(bytes,length); shb_pa3_poll(0,8000000,0,0);
    CHECK(waiting && !g_shb_pa3.tx_busy);
    shb_pa3_poll(9,8000000,0,0);CHECK(!g_shb_pa3.tx_busy);
    shb_pa3_poll(10,8000000,0,0);CHECK(g_shb_pa3.tx_busy);
    CHECK(DMA1_Channel3->CNDTR==470 && TIM3->ARR==207 && TIM3->PSC==0);
    CHECK(((GPIOA->CRL>>12)&15)==6);
    CHECK((USART2->CR1&USART_CR1_RE)==0);
    ShbBridgeParser decoder={0}; ShbBridgeFrame response={0}; unsigned replies=0;
    for(unsigned i=0;i<REPLY_BYTES;++i) {
        CHECK(tx_words[i*10]==(PA3<<16) && tx_words[i*10+9]==PA3);
        uint8_t byte=0;
        for(unsigned bit=0;bit<8;++bit) {
            uint32_t word=tx_words[i*10+1+bit];CHECK(word==PA3 || word==(PA3<<16));
            if(word==PA3) byte|=(uint8_t)(1u<<bit);
        }
        if(shb_bridge_feed(&decoder,byte,0,&response)) ++replies;
    }
    CHECK(replies==1 && response.operation==0x82 && response.session==0x12345678);
    CHECK(response.sequence==0xffffffffu && response.length==32);
    CHECK(memcmp(response.payload,"STM1",4)==0 && response.payload[8]==0);
    DMA1_Channel3->CNDTR=0; DMA1->ISR=DMA_ISR_TCIF3; DMA1_Channel3_IRQHandler();
    CHECK(g_shb_pa3.tx_frames==1 && !g_shb_pa3.tx_busy && !TIM3->CR1);
    CHECK(GPIOA->BSRR==PA3 && ((GPIOA->CRL>>12)&15)==8);
    CHECK((USART2->CR1&USART_CR1_RE)!=0);
    CHECK(shb_pa3_init(8000000));length=request(bytes,2,1);
    input(bytes,length);shb_pa3_poll(0,8000000,3,0);shb_pa3_poll(10,8000000,3,0);
    shb_pa3_poll(90,8000000,3,0);
    CHECK(!g_shb_pa3.tx_busy && g_shb_pa3.tx_errors==1 && GPIOA->BSRR==PA3);
    CHECK(shb_pa3_init(8000000));input(bytes,length);
    shb_pa3_poll(0,8000000,0,0);shb_pa3_poll(10,8000000,0,0);
    DMA1->ISR=DMA_ISR_TEIF3;DMA1_Channel3_IRQHandler();
    CHECK(g_shb_pa3.tx_errors==1 && !g_shb_pa3.tx_busy);
    CHECK(shb_pa3_init(8000000));
    for(unsigned i=0;i<150;++i) {uint8_t byte=0;input(&byte,1);}
    CHECK(rx_fault && g_shb_pa3.rx_errors>0);shb_pa3_poll(0,8000000,0,0);
    CHECK(!rx_fault && !waiting);
    input(bytes,length);shb_pa3_poll(0xfffffffau,8000000,0,0);shb_pa3_poll(5,8000000,0,0);
    CHECK(g_shb_pa3.tx_busy);
    CHECK(shb_pa3_init(8000000));length=request(bytes,2,0);input(bytes,length);
    shb_pa3_poll(0,8000000,0,0);CHECK(!waiting && g_shb_pa3.invalid_frames==1);
    length=request(bytes,1,1);input(bytes,length);shb_pa3_poll(0,8000000,0,0);
    CHECK(!waiting && g_shb_pa3.invalid_frames==2);
    USART2->SR=USART_SR_ORE;USART2_IRQHandler();CHECK(rx_fault);
    shb_pa3_stop();CHECK(!USART2->CR1 && !TIM3->CR1 && GPIOA->BSRR==PA3);
    printf("PA3 register doubles: %u checks OK\n",checks);
    return 0;
}
