#include "dali_timing.h"
bool shb_dali_timing_valid(const ShbPhysicalTiming *t) {
    ShbDaliRx rx;
    return t && t->selected && shb_dali_rx_init(&rx, t->receive) && t->forward_end_us >= 15834 &&
           t->forward_end_us < 30000 && t->reply_start_min_us > 0 &&
           t->reply_start_min_us < t->reply_start_max_us &&
           t->reply_end_us >= (uint32_t)t->reply_start_max_us + 18u * t->receive.half_max_us +
                                  t->receive.stop_min_us &&
           t->reply_end_us < 30000 && t->forward_guard_us > 0 && t->forward_guard_us < 30000 &&
           t->backward_guard_us > 0 && t->backward_guard_us < 30000 && t->quiet_us > 0 &&
           t->quiet_us < 30000;
}
