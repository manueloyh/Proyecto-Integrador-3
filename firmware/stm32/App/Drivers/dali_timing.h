#ifndef SHB_DALI_TIMING_H
#define SHB_DALI_TIMING_H
#include "dali_rx.h"
typedef struct {
    bool selected;
    ShbRxTiming receive;
    uint16_t forward_end_us;
    uint16_t reply_start_min_us, reply_start_max_us, reply_end_us;
    uint16_t forward_guard_us, backward_guard_us, quiet_us;
} ShbPhysicalTiming;
/* Checks internal consistency only, not compliance with a specific IEC edition. */
bool shb_dali_timing_valid(const ShbPhysicalTiming *);
#endif
