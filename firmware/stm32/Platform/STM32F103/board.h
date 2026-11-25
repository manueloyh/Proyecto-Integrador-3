#ifndef SHB_BOARD_H
#define SHB_BOARD_H
#include "p3.h"
#include "p3_pot.h"
bool shb_board_init(void);
void shb_board_panic(uint32_t reason);
uint32_t shb_board_millis(void);
P3Port shb_board_dali(void);
void shb_board_inputs(uint32_t now, bool *j1, bool *j2);
/* Physical ESP32/PA3 transport intentionally offline until its separate implementation.
 * Session means a verified link/READY, not merely bytes or a TCP connection. */
bool shb_board_host_session(uint32_t *epoch,uint16_t *source);
size_t shb_board_host_read(uint8_t *bytes,size_t capacity);
bool shb_board_host_write(const uint8_t *bytes,size_t length);
#endif
