#ifndef SHB_LOCAL_INPUTS_H
#define SHB_LOCAL_INPUTS_H
#include "gateway.h"
#include "p3_pot.h"
typedef struct {
    bool candidate[2],stable[2],released[2],was_ready[2];
    uint32_t since[2],pot_revision[2];
    ShbLocalEdit edit[2];
} ShbInputs;
void shb_inputs_init(ShbInputs *);
/* PA0/PA1 levels are physical closed-to-GND. Latest edits retain release values. */
void shb_inputs_sample(ShbInputs *, uint32_t now, bool j1, bool j2,
                       uint8_t ready_mask, const volatile P3Pot *);
#endif
