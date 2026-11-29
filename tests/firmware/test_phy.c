/* Actual RTOS backend under register doubles. Capture timestamps/flags are injected;
 * this does not emulate STM32 timing, DMA arbitration, electrical levels or NVIC. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "stm32f1xx.h"
static RCC_TypeDef test_rcc;
static GPIO_TypeDef test_a,test_b,test_c;
static TIM_TypeDef test_tim1,test_tim2;
static DMA_TypeDef test_dma;
static DMA_Channel_TypeDef test_channel5;
static DBGMCU_TypeDef test_debug;
static NVIC_Type test_nvic;
#undef NVIC
#define NVIC (&test_nvic)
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
#define __NOP() ((void)0)
#define __disable_irq() ((void)0)
#define __enable_irq() ((void)0)
#undef NVIC_SetPriority
#undef NVIC_EnableIRQ
#undef NVIC_ClearPendingIRQ
#define NVIC_SetPriority(irq,p) ((void)(irq),(void)(p))
#define NVIC_EnableIRQ(irq) ((void)(irq))
#define NVIC_ClearPendingIRQ(irq) ((void)(irq))
uint32_t SystemCoreClock=8000000u;
void SystemCoreClockUpdate(void) {}
/* This test isolates DALI; the PA3 backend has its own register-double test. */
bool shb_pa3_init(uint32_t hz) { return hz==8000000u; }
void shb_pa3_stop(void) {}
void shb_pa3_poll(uint32_t now,uint32_t hz,uint32_t ready,uint32_t online) {
    (void)now;(void)hz;(void)ready;(void)online;
}
#include "../../Software/firmware/stm32/Platform/STM32F103/board.c"
volatile ShbRtosStatus g_shb_rtos;
ShbHostControl g_shb_host;
volatile P3Adc g_p3_adc;
void p3_adc_init(uint32_t now) { (void)now; }
void p3_adc_tick(volatile P3Pot *p,uint32_t now) { (void)p;(void)now; }
static unsigned checks,yields;
static uint32_t tick,absolute_us,deadline_us;
static bool tx_scheduled,inject_reply,broken_dma,missing_irq,frozen_rx;
static uint8_t reply;
static unsigned next_edge,total_edges;
static P3Edge reply_edges[20];
#define CHECK(x) do { ++checks;if(!(x)){fprintf(stderr,"PHY line %u: %s\n",__LINE__,#x);exit(1);} }while(0)
TickType_t xTaskGetTickCount(void) { return tick; }
static void capture(uint16_t stamp,uint8_t bus_high) {
    TIM2->CCR3=stamp;TIM2->SR=TIM_SR_CC3IF;
    TIM2->CCER=TIM_CCER_CC3E|(bus_high?TIM_CCER_CC3P:0);
    TIM2_IRQHandler(); TIM2->SR=0; /* Model CCR3 read-to-clear. */
}
void vTaskDelay(uint32_t ms) {
    ++yields;
    while(ms--) {
        if((TIM1->CR1&TIM_CR1_CEN) && !tx_scheduled) {
            tx_scheduled=true;deadline_us=absolute_us+(uint16_t)(TIM2->CCR4-TIM2->CNT);
        }
        for(unsigned us=0;us<1000;++us) {
            ++absolute_us; if(!(frozen_rx && tx_done)) TIM2->CNT=(uint16_t)absolute_us;
            if(tx_scheduled && absolute_us==deadline_us && !missing_irq) {
                DMA1->ISR=broken_dma?DMA_ISR_TEIF5:DMA_ISR_TCIF5;
                TIM2->SR=TIM_SR_CC4IF|TIM_SR_CC3IF; /* stale TX echo must be discarded */
                TIM2_IRQHandler();CHECK(edge_count==0);CHECK(!TIM1->CR1);
            }
            if(inject_reply && tx_scheduled && next_edge<total_edges &&
                absolute_us==deadline_us+3000u+reply_edges[next_edge].us) {
                capture((uint16_t)absolute_us,reply_edges[next_edge].high);++next_edge;
            }
        }
        ++tick;
    }
}
static void reset(uint32_t start,uint8_t value) {
    memset(&test_tim1,0,sizeof(test_tim1));memset(&test_tim2,0,sizeof(test_tim2));
    memset(&test_dma,0,sizeof(test_dma));memset(&test_channel5,0,sizeof(test_channel5));
    memset(&test_b,0,sizeof(test_b));
    tick=0;absolute_us=start;TIM2->CNT=(uint16_t)start;last_activity=(uint16_t)(start-13000u);
    edge_count=0;overrun=collect=false;tx_scheduled=false;missing_irq=broken_dma=frozen_rx=false;tx_done=false;inject_reply=true;
    reply=value;next_edge=total_edges=0;uint8_t previous=1;
    for(unsigned h=0;h<=18;++h) {
        unsigned bit=h<2?1u: h<18?((value>>(7u-(h-2u)/2u))&1u):1u;
        uint8_t high=h>=18?1u:(h&1u)?(uint8_t)bit:(uint8_t)!bit;
        if(high!=previous) {reply_edges[total_edges++]=(P3Edge){(uint16_t)(h*417u),high};previous=high;}
    }
}
int main(void) {
    for(unsigned v=0;v<256;++v) {
        reset(v&1u?65500u:0u,(uint8_t)v);uint8_t answer=0;
        CHECK(exchange(0,0x191,true,&answer)==P3_ANSWER);CHECK(answer==reply);
        CHECK(tick>=55);CHECK(!collect && !TIM1->CR1 && !DMA1_Channel5->CCR);
        CHECK(GPIOA->BSRR==(1u<<8));CHECK((TIM2->DIER&TIM_DIER_CC4IE)==0);
    }
    reset(0,255);inject_reply=false;uint8_t answer=0;
    CHECK(exchange(0,0x191,true,&answer)==P3_SILENT);
    reset(0,255);broken_dma=true;CHECK(exchange(0,0x191,true,&answer)==P3_TRANSPORT_ERROR);
    reset(0,255);missing_irq=true;CHECK(exchange(0,0x191,true,&answer)==P3_TRANSPORT_ERROR);CHECK(tick>=80);
    CHECK(GPIOA->BSRR==(1u<<8));
    reset(0,255);frozen_rx=true;inject_reply=false;
    CHECK(exchange(0,0x191,true,&answer)==P3_TRANSPORT_ERROR);CHECK(tick>=80);
    reset(0,255);test_b.IDR=1u<<10;CHECK(exchange(0,0x191,true,&answer)==P3_TRANSPORT_ERROR);CHECK(tick==50);
    reset(0,255);collect=true;
    for(unsigned i=0;i<25;++i) capture((uint16_t)(i*417u),(uint8_t)(i&1u));
    CHECK(edge_count==24 && overrun);CHECK(yields>0);
    printf("RTOS DMA/capture backend: %u checks OK; 256 responses, wrap, stale echo, timeout, overflow, idle release (register doubles)\n",checks);
    return 0;
}
