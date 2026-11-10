#include "dali_rx.h"
#include <string.h>
bool shb_dali_rx_init(ShbDaliRx *rx, ShbRxTiming timing) {
    memset(rx, 0, sizeof(*rx));
    rx->timing = timing;
    return timing.half_min_us > 0 && timing.half_min_us < timing.half_max_us &&
           timing.half_max_us < 2u * timing.half_min_us &&
           timing.stop_min_us >= 2u * timing.half_max_us;
}
static void fill(ShbDaliRx *rx, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        if (rx->count < 18)
            rx->halves[rx->count++] = rx->level;
        else if (!rx->level)
            rx->invalid = true;
    }
}
void shb_dali_rx_edge(ShbDaliRx *rx, uint16_t now, bool level) {
    if (rx->invalid)
        return;
    if (!rx->active) {
        if (level)
            return;
        rx->active = true;
        rx->level = false;
        rx->last_edge = now;
        return;
    }
    uint16_t delta = (uint16_t)(now - rx->last_edge);
    if (level == rx->level) {
        rx->invalid = true;
        return;
    }
    unsigned count = 0;
    if (delta >= rx->timing.half_min_us && delta <= rx->timing.half_max_us)
        count = 1;
    else if (delta >= 2u * rx->timing.half_min_us && delta <= 2u * rx->timing.half_max_us)
        count = 2;
    else {
        rx->invalid = true;
        return;
    }
    fill(rx, count);
    rx->last_edge = now;
    rx->level = level;
}
bool shb_dali_rx_finish(ShbDaliRx *rx, uint16_t now, uint8_t *out) {
    if (!out || !rx->active || rx->invalid || !rx->level ||
        (uint16_t)(now - rx->last_edge) < rx->timing.stop_min_us)
        return false;
    /* Last high half can merge with stop; only a remaining high half is legal. */
    if (rx->count == 17) {
        if ((uint16_t)(now - rx->last_edge) <
            (uint32_t)rx->timing.stop_min_us + rx->timing.half_max_us)
            return false;
        fill(rx, 1);
    }
    if (rx->count != 18 || rx->halves[0] != 0 || rx->halves[1] != 1) {
        rx->invalid = true;
        return false;
    }
    uint8_t answer = 0;
    for (unsigned i = 2; i < 18; i += 2) {
        if (rx->halves[i] == rx->halves[i + 1]) {
            rx->invalid = true;
            return false;
        }
        answer = (uint8_t)((answer << 1) | rx->halves[i + 1]);
    }
    *out = answer;
    rx->active = false;
    return true;
}
