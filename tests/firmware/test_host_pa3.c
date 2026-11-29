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
#include "../../Software/firmware/stm32/Platform/STM32F103/host_pa3.c"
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
    for(unsigned i=0;i<47;++i) {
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
    /* The same hardware backend carries variable-size STATUS plus opaque KVT.
     * Exercise the longest operational reply, not just the old47-byte probe. */
    CHECK(shb_pa3_init(8000000));
    shb_control_tick(&g_shb_host,0,(ShbHostSnapshot){3,0,3,0});
    ShbBridgeFrame rpc={.operation=3,.sequence=1,.session=77};
    ShbKvtFrame control={.type=5,.seq=1,.length=4,.payload={1,1,0xff,0x10}};
    rpc.length=(uint8_t)shb_kvt_encode(&control,rpc.payload);
    length=shb_bridge_encode(&rpc,bytes);input(bytes,length);
    shb_pa3_poll(0,8000000,3,0);shb_pa3_poll(10,8000000,3,0);
    CHECK(g_shb_host.opened && !shb_control_online(&g_shb_host));
    CHECK(DMA1_Channel3->CNDTR==340);
    DMA1_Channel3->CNDTR=0;DMA1->ISR=DMA_ISR_TCIF3;DMA1_Channel3_IRQHandler();
    rpc.sequence=2;control.seq=2;control.length=2;control.payload[1]=3;
    rpc.length=(uint8_t)shb_kvt_encode(&control,rpc.payload);
    length=shb_bridge_encode(&rpc,bytes);input(bytes,length);
    shb_pa3_poll(20,8000000,3,0);shb_pa3_poll(30,8000000,3,0);
    CHECK(shb_control_online(&g_shb_host));
    DMA1_Channel3->CNDTR=0;DMA1->ISR=DMA_ISR_TCIF3;DMA1_Channel3_IRQHandler();
    ShbKvtFrame output={.type=2,.seq=42,.length=32};
    uint8_t full[41];size_t full_length=shb_kvt_encode(&output,full);
    CHECK(shb_control_write(&g_shb_host,full,full_length));
    rpc.sequence=3;rpc.length=0;length=shb_bridge_encode(&rpc,bytes);input(bytes,length);
    shb_pa3_poll(40,8000000,3,0);shb_pa3_poll(50,8000000,3,0);
    CHECK(DMA1_Channel3->CNDTR==750 && !g_shb_host.tx_length);
    decoder=(ShbBridgeParser){0};replies=0;
    for(unsigned i=0;i<75;++i) {
        uint8_t byte=0;
        CHECK(tx_words[i*10]==(PA3<<16) && tx_words[i*10+9]==PA3);
        for(unsigned bit=0;bit<8;++bit) if(tx_words[i*10+1+bit]==PA3) byte|=(uint8_t)(1u<<bit);
        if(shb_bridge_feed(&decoder,byte,50,&response)) ++replies;
    }
    CHECK(replies==1 && response.operation==0x83 && response.length==60 && response.session==77);
    CHECK(memcmp(response.payload+19,full,41)==0);
    /* A DMA fault closes the application session as well as releasing PA3. */
    DMA1->ISR=DMA_ISR_TEIF3;DMA1_Channel3_IRQHandler();CHECK(!shb_control_online(&g_shb_host));
    printf("PA3 register doubles: %u checks OK\n",checks);
    return 0;
}
