#ifndef SHB_HOST_PA3_H
#define SHB_HOST_PA3_H
#include <stdbool.h>
#include <stdint.h>
#include "host_control.h"
typedef struct {
    uint32_t version,rx_bytes,rx_frames,tx_frames,rx_errors,tx_errors,invalid_frames;
    uint32_t tx_busy,last_sequence,last_nonce;
} ShbPa3Status;
extern volatile ShbPa3Status g_shb_pa3;
extern ShbHostControl g_shb_host;
bool shb_pa3_init(uint32_t clock_hz);
void shb_pa3_stop(void);
/* Diagnostic op2 never enables KNX; op3 carries the ADR0007 control/KVT profile. */
void shb_pa3_poll(uint32_t now,uint32_t clock_hz,uint32_t ready_mask,uint32_t host_online);
void USART2_IRQHandler(void);
void DMA1_Channel3_IRQHandler(void);
#endif
