#include "p3.h"
void p3_encode(uint16_t frame, uint32_t out[P3_FRAME_HALVES]) {
    /* PA8 high releases the bus. Start/data 1 = low,high on the bus. */
    for (unsigned i = 0; i < P3_FRAME_HALVES; ++i) {
        bool high = true;
        if (i < 34) {
            unsigned bit = i < 2 ? 1u : (frame >> (16u - i / 2u)) & 1u;
            high = (i & 1u) ? bit != 0 : bit == 0;
        }
        out[i] = high ? (1u << 8) : (1u << 24);
    }
}
bool p3_decode(const P3Edge *edges, size_t count, uint16_t now, uint8_t *answer) {
    if (!edges || !answer || count < 2 || count > 18 || edges[0].high)
        return false;
    uint8_t halves[18];
    unsigned n = 0;
    for (size_t i = 1; i < count; ++i) {
        if (edges[i].high == edges[i - 1].high)
            return false;
        uint16_t delta = (uint16_t)(edges[i].us - edges[i - 1].us);
        unsigned add = delta >= 333 && delta <= 500 ? 1u :
                       delta >= 666 && delta <= 1000 ? 2u : 0u;
        if (!add || n + add > 18)
            return false;
        while (add--)
            halves[n++] = edges[i - 1].high;
    }
    if (!edges[count - 1].high)
        return false;
    uint16_t quiet = (uint16_t)(now - edges[count - 1].us);
    if (n == 17 && quiet >= 2085)
        halves[n++] = 1;
    else if (quiet < 1668)
        return false;
    if (n != 18 || halves[0] != 0 || halves[1] != 1)
        return false;
    uint8_t value = 0;
    for (unsigned i = 2; i < 18; i += 2) {
        if (halves[i] == halves[i + 1])
            return false;
        value = (uint8_t)((value << 1) | halves[i + 1]);
    }
    *answer = value;
    return true;
}
