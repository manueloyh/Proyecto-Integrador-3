/* Regression for the actual 0xE0 readback reported by the user. Register
 * doubles test encoding and isolation; they do not identify or emulate silicon. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stm32f1xx.h"
static NVIC_Type test_nvic;
#undef NVIC
#define NVIC (&test_nvic)
#include "irq_priority.h"
#include "FreeRTOSConfig.h"
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { \
    fprintf(stderr,"IRQ priority line %u: %s\n",__LINE__,#x); exit(1); } } while (0)

int main(void) {
    const unsigned measured_mask=0xe0;
    /* The old value fails the exact FreeRTOS condition observed at port.c:340. */
    CHECK(((5u << 4) & ~measured_mask)!=0);
    CHECK(((5u << 4) & measured_mask)==0x40);
    CHECK(configPRIO_BITS==3);
    /* The preemptible diagnostic callback must actually be enabled. */
    CHECK(configUSE_IDLE_HOOK==1);
    CHECK(configMAX_SYSCALL_INTERRUPT_PRIORITY==0xa0);
    CHECK(configKERNEL_INTERRUPT_PRIORITY==0xe0);
    CHECK((configMAX_SYSCALL_INTERRUPT_PRIORITY & ~measured_mask)==0);
    CHECK((configMAX_SYSCALL_INTERRUPT_PRIORITY & measured_mask)!=0);
    CHECK((configKERNEL_INTERRUPT_PRIORITY & ~measured_mask)==0);
    CHECK(configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY<=configLIBRARY_LOWEST_INTERRUPT_PRIORITY);
    /* ST's four-bit declaration stays intact. Raw byte writes are deliberate. */
    CHECK(__NVIC_PRIO_BITS==4);
    memset(&test_nvic,0x5a,sizeof(test_nvic));
    for(unsigned p=0;p<8;++p) {
        shb_nvic_set_priority(USART2_IRQn,p);
        CHECK(NVIC->IP[USART2_IRQn]==p*32u);
        CHECK((NVIC->IP[USART2_IRQn] & ~measured_mask)==0);
        CHECK(NVIC->IP[USART2_IRQn-1]==0x5a);
        CHECK(NVIC->IP[USART2_IRQn+1]==0x5a);
    }
    shb_nvic_set_priority(TIM2_IRQn,SHB_IRQ_DALI_PRIORITY);
    shb_nvic_set_priority(DMA1_Channel3_IRQn,SHB_IRQ_PA3_DMA_PRIORITY);
    shb_nvic_set_priority(USART2_IRQn,SHB_IRQ_PA3_UART_PRIORITY);
    CHECK(NVIC->IP[TIM2_IRQn]==0x00);
    CHECK(NVIC->IP[DMA1_Channel3_IRQn]==0xc0);
    CHECK(NVIC->IP[USART2_IRQn]==0xe0);
    CHECK(NVIC->IP[TIM2_IRQn]<configMAX_SYSCALL_INTERRUPT_PRIORITY);
    CHECK(NVIC->IP[DMA1_Channel3_IRQn]>=configMAX_SYSCALL_INTERRUPT_PRIORITY);
    CHECK(NVIC->IP[USART2_IRQn]>=configMAX_SYSCALL_INTERRUPT_PRIORITY);
    CHECK(NVIC->IP[DMA1_Channel3_IRQn]<NVIC->IP[USART2_IRQn]);
    CHECK(NVIC->IP[USART2_IRQn]==configKERNEL_INTERRUPT_PRIORITY);
    printf("Measured NVIC 0xE0 regression: %u checks OK; FreeRTOS and PA3 priorities coherent (register doubles)\n",checks);
    return 0;
}
