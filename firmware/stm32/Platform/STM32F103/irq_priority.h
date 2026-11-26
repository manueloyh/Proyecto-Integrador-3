#ifndef SHB_IRQ_PRIORITY_H
#define SHB_IRQ_PRIORITY_H
#include "stm32f1xx.h"

/* Bank profile measured on 2026-11-25: FreeRTOS read back 0xE0 from IRQ0.
 * This is evidence of three implemented priority bits, not a silicon ID.
 * The unmodified ST CMSIS header declares four bits. Use raw priority bytes
 * here so the application and FreeRTOS agree for this measured board.
 * Revalidate this explicit profile when replacing the MCU module. */
#define SHB_IRQ_PRIORITY_BITS 3U
#define SHB_IRQ_LOWEST_PRIORITY ((1U << SHB_IRQ_PRIORITY_BITS) - 1U)
#define SHB_IRQ_RAW(priority) ((priority) << (8U - SHB_IRQ_PRIORITY_BITS))
#define SHB_IRQ_MAX_SYSCALL_PRIORITY 5U
#define SHB_IRQ_DALI_PRIORITY 0U
#define SHB_IRQ_PA3_DMA_PRIORITY 6U
#define SHB_IRQ_PA3_UART_PRIORITY 7U

/* External IRQs and bounded constants only. System handler priorities remain
 * owned by the FreeRTOS port. This does not change DMA arbitration levels. */
static inline void shb_nvic_set_priority(IRQn_Type irq, uint32_t priority) {
    NVIC->IP[(uint32_t)irq] = (uint8_t)SHB_IRQ_RAW(priority);
}
#endif
