/* Adapted from integration base0249502: preserve inline data for DPT3.007. */
#include "knx_protocol.h"
bool shb_knx_decode(const uint8_t *p, size_t n, ShbKnxGroup *out) {
    if (!p || !out || n < 9 || n > 10 || !(p[0] & 0x80) || (p[0] & 0x53) != 0x10 ||
        !(p[5] & 0x80) || n != (size_t)(8 + (p[5] & 15)) || p[6] != 0) return false;
    uint8_t check = 0;
    for (size_t i = 0; i < n; ++i) check ^= p[i];
    if (check != 0xff) return false;
    uint8_t apci = p[7] & 0xc0;
    if (apci == 0xc0 || (apci == 0 && (n != 9 || p[7] != 0)) ||
        (n == 10 && (p[7] & 0x3f))) return false;
    *out = (ShbKnxGroup){
        (uint16_t)(((uint16_t)p[1] << 8) | p[2]),
        (uint16_t)(((uint16_t)p[3] << 8) | p[4]),
        apci == 0 ? SHB_GROUP_READ : apci == 0x40 ? SHB_GROUP_RESPONSE : SHB_GROUP_WRITE,
        apci == 0 ? 0 : n == 9 ? 6 : 8, n == 9 ? (uint8_t)(p[7] & 0x3f) : p[8]};
    return true;
}
size_t shb_knx_encode(const ShbKnxGroup *g, uint8_t out[10]) {
    if (!g || !out || (unsigned)g->operation > SHB_GROUP_WRITE) return 0;
    bool read = g->operation == SHB_GROUP_READ;
    if ((read && (g->size != 0 || g->value != 0)) ||
        (!read && ((g->size != 1 && g->size != 4 && g->size != 8) ||
         (g->size == 1 && g->value > 1) || (g->size == 4 && g->value > 15)))) return 0;
    size_t n = !read && g->size == 8 ? 10 : 9;
    out[0] = 0xbc; out[1] = (uint8_t)(g->source >> 8); out[2] = (uint8_t)g->source;
    out[3] = (uint8_t)(g->destination >> 8); out[4] = (uint8_t)g->destination;
    out[5] = (uint8_t)(0xe0 | (n - 8)); out[6] = 0;
    out[7] = read ? 0 : g->operation == SHB_GROUP_RESPONSE ? 0x40 : 0x80;
    if (!read) { if (n == 10) out[8] = g->value; else out[7] |= g->value; }
    uint8_t check = 0xff;
    for (size_t i = 0; i < n - 1; ++i) check ^= out[i];
    out[n - 1] = check;
    return n;
}
