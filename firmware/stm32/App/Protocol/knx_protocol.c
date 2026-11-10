#include "knx_protocol.h"
bool shb_knx_decode(const uint8_t *p, size_t n, ShbKnxGroup *out) {
    if (!p || !out || n < 9 || n > 10 || !(p[0] & 0x80) || (p[0] & 0x53) != 0x10 ||
        !(p[5] & 0x80) || n != (size_t)(8 + (p[5] & 15)) || p[6] != 0)
        return false;
    uint8_t check = 0;
    for (size_t i = 0; i < n; ++i)
        check ^= p[i];
    if (check != 0xff)
        return false;
    uint8_t apci = p[7] & 0xc0;
    if (apci == 0xc0)
        return false;
    if (apci == 0 && (n != 9 || p[7] != 0))
        return false;
    if (apci != 0 && ((n == 9 && (p[7] & 0x3e)) || (n == 10 && (p[7] & 0x3f))))
        return false;
    out->source = (uint16_t)(((uint16_t)p[1] << 8) | p[2]);
    out->destination = (uint16_t)(((uint16_t)p[3] << 8) | p[4]);
    out->operation = apci == 0      ? SHB_GROUP_READ
                     : apci == 0x40 ? SHB_GROUP_RESPONSE
                                    : SHB_GROUP_WRITE;
    out->size = apci == 0 ? 0 : n == 9 ? 1 : 8;
    out->value = n == 9 ? (p[7] & 1) : p[8];
    return true;
}
size_t shb_knx_encode(const ShbKnxGroup *g, bool scaling, uint8_t out[10]) {
    if (!g || !out || g->operation > SHB_GROUP_WRITE ||
        (g->operation != SHB_GROUP_READ && !scaling && g->value > 1))
        return 0;
    size_t n = scaling && g->operation != SHB_GROUP_READ ? 10 : 9;
    out[0] = 0xbc;
    out[1] = (uint8_t)(g->source >> 8);
    out[2] = (uint8_t)g->source;
    out[3] = (uint8_t)(g->destination >> 8);
    out[4] = (uint8_t)g->destination;
    out[5] = (uint8_t)(0xe0 | (n - 8));
    out[6] = 0;
    out[7] = g->operation == SHB_GROUP_READ ? 0 : g->operation == SHB_GROUP_RESPONSE ? 0x40 : 0x80;
    if (g->operation != SHB_GROUP_READ) {
        if (scaling)
            out[8] = g->value;
        else
            out[7] |= g->value;
    }
    uint8_t check = 0xff;
    for (size_t i = 0; i < n - 1; ++i)
        check ^= out[i];
    out[n - 1] = check;
    return n;
}
