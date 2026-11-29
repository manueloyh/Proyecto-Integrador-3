#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H
#include <stdint.h>
#include "irq_priority.h"
extern uint32_t SystemCoreClock;
void shb_board_panic(uint32_t reason);
#define configUSE_PREEMPTION 1
#define configUSE_TIME_SLICING 1
#define configCPU_CLOCK_HZ SystemCoreClock
#define configTICK_RATE_HZ 1000
#define configMAX_PRIORITIES 4
#define configMINIMAL_STACK_SIZE 128
#define configMAX_TASK_NAME_LEN 16
#define configSUPPORT_STATIC_ALLOCATION 1
#define configSUPPORT_DYNAMIC_ALLOCATION 0
#define configUSE_TIMERS 0
#define configUSE_MUTEXES 0
#define configUSE_RECURSIVE_MUTEXES 0
#define configUSE_COUNTING_SEMAPHORES 0
#define configUSE_TASK_NOTIFICATIONS 1
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_IDLE_HOOK 1
#define configUSE_TICK_HOOK 0
#define configUSE_16_BIT_TICKS 0
#define configUSE_TRACE_FACILITY 0
#define configUSE_NEWLIB_REENTRANT 0
#define configPRIO_BITS SHB_IRQ_PRIORITY_BITS
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY SHB_IRQ_LOWEST_PRIORITY
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY SHB_IRQ_MAX_SYSCALL_PRIORITY
#define configKERNEL_INTERRUPT_PRIORITY SHB_IRQ_RAW(configLIBRARY_LOWEST_INTERRUPT_PRIORITY)
#define configMAX_SYSCALL_INTERRUPT_PRIORITY SHB_IRQ_RAW(configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY)
#define INCLUDE_vTaskDelay 1
#define INCLUDE_vTaskDelayUntil 1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define configASSERT(x)                                                                            \
    do {                                                                                           \
        if (!(x))                                                                                  \
            shb_board_panic(1);                                                                    \
    } while (0)
#define vPortSVCHandler SVC_Handler
#define xPortPendSVHandler PendSV_Handler
#define xPortSysTickHandler SysTick_Handler
#endif
