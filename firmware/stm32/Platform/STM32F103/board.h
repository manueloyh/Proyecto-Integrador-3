#ifndef SHB_BOARD_H
#define SHB_BOARD_H
#include "board_config.h"
typedef struct {
    volatile uint32_t fault, uart_overruns, uart_errors, late_compares, rx_errors;
} ShbBoardDiagnostics;
extern ShbBoardDiagnostics shb_board_diagnostics;
bool shb_board_init(void);
void shb_board_release(void);
void shb_board_panic(uint32_t reason);
bool shb_board_sample(uint16_t *adc, bool switches[2]);
ShbDaliPort shb_board_dali_port(void);
void shb_board_bus_lost(void);
/* One task owns reader and writer. False means continuity lost: reset parser
 * and close session. DMA HT/TC accounting requires continuous service <22 ms. */
bool shb_board_uart_read(uint8_t *out, unsigned capacity, unsigned *count);
void shb_board_uart_lost(void);
bool shb_board_uart_write(const uint8_t *bytes, unsigned count);
#endif
