#ifndef SHB_DALI_RX_H
#define SHB_DALI_RX_H
#include <stdbool.h>
#include <stdint.h>
/* Logical bus-level edges, timestamps from a 1 MHz 16-bit capture timer. */
typedef struct {
    uint16_t half_min_us, half_max_us, stop_min_us;
} ShbRxTiming;
typedef struct {
    ShbRxTiming timing;
    uint16_t last_edge;
    uint8_t halves[18], count;
    bool active, level, invalid;
} ShbDaliRx;
bool shb_dali_rx_init(ShbDaliRx *, ShbRxTiming);
void shb_dali_rx_edge(ShbDaliRx *, uint16_t timestamp, bool bus_level);
/* Call after configured stop interval, before timer wraps. Returns one byte or
 * false. invalid differentiates corrupt/incomplete frame from no start. */
bool shb_dali_rx_finish(ShbDaliRx *, uint16_t timestamp, uint8_t *out);
#endif
