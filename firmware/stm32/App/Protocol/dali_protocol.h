#ifndef SHB_DALI_PROTOCOL_H
#define SHB_DALI_PROTOCOL_H
#include <stdbool.h>
#include <stdint.h>
typedef enum {
    SHB_DALI_OFF,
    SHB_DALI_LEVEL,
    SHB_DALI_STATUS,
    SHB_DALI_ACTUAL_LEVEL,
    SHB_DALI_PRESENT
} ShbDaliCommand;
bool shb_dali_frame(uint8_t address, ShbDaliCommand command, uint8_t level, uint8_t out[2]);
/* Offline logical bus levels: start + 16 data bits + 2 stop bits, 38 half-bits.
 * GPIO PA8 equals logical bus level; PB10 sampling must be inverted by driver.
 * This is not a timing profile or permission to energize the bus. */
void shb_dali_halves(const uint8_t frame[2], uint8_t out[38]);
#endif
