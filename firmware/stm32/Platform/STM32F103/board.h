#ifndef SHB_BOARD_H
#define SHB_BOARD_H
#include "p3.h"
#include "p3_pot.h"
bool shb_board_init(void);
void shb_board_panic(uint32_t reason);
uint32_t shb_board_millis(void);
P3Port shb_board_dali(void);
void shb_board_inputs(uint32_t now, bool *j1, bool *j2);
/* ADR0007: session lease and KVT admission are owned by Task_KNX. */
bool shb_board_host_session(uint32_t *epoch,uint16_t *source);
void shb_board_host_abort(void);
size_t shb_board_host_read(uint8_t *bytes,size_t capacity);
bool shb_board_host_write(const uint8_t *bytes,size_t length);
#endif
