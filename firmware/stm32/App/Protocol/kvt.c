#include "kvt.h"
#include <string.h>
uint16_t shb_kvt_crc(const uint8_t *p, size_t n) {
    uint16_t crc = 0xffff;
    for (size_t i = 0; i < n; ++i) {
        crc ^= (uint16_t)((uint16_t)p[i] << 8);
        for (unsigned j = 0; j < 8; ++j)
            crc = (uint16_t)((crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1);
    }
    return crc;
}
size_t shb_kvt_encode(const ShbKvtFrame *f, uint8_t out[SHB_KVT_FRAME]) {
    if (!f || !out || f->length > SHB_KVT_PAYLOAD)
        return 0;
    out[0] = 0xa5;
    out[1] = 0x5a;
    out[2] = 1;
    out[3] = f->type;
    out[4] = f->seq;
    out[5] = f->length;
    out[6] = 0;
    memcpy(out + 7, f->payload, f->length);
    uint16_t crc = shb_kvt_crc(out + 2, (size_t)f->length + 5);
    out[7 + f->length] = (uint8_t)crc;
    out[8 + f->length] = (uint8_t)(crc >> 8);
    return (size_t)f->length + 9;
}
void shb_kvt_reset(ShbKvtParser *p) {
    p->used = 0;
}
static void drop(ShbKvtParser *p, size_t n, uint32_t now) {
    memmove(p->bytes, p->bytes + n, p->used - n);
    p->used -= n;
    p->candidate_ms = now;
}
static void scan(ShbKvtParser *p, uint32_t now, ShbKvtReceive receive, void *ctx) {
    while (p->used) {
        if (p->bytes[0] != 0xa5 || (p->used > 1 && p->bytes[1] != 0x5a)) {
            drop(p, 1, now);
            continue;
        }
        if ((uint32_t)(now - p->candidate_ms) >= 100) {
            ++p->timeouts;
            drop(p, 1, now);
            continue;
        }
        if (p->used < 7)
            return;
        if (p->bytes[2] != 1 || p->bytes[6] != 0 || p->bytes[5] > SHB_KVT_PAYLOAD) {
            ++p->invalid;
            drop(p, 1, now);
            continue;
        }
        size_t n = (size_t)p->bytes[5] + 9;
        if (p->used < n)
            return;
        uint16_t crc = (uint16_t)(p->bytes[n - 2] | ((uint16_t)p->bytes[n - 1] << 8));
        if (crc != shb_kvt_crc(p->bytes + 2, n - 4)) {
            ++p->invalid;
            drop(p, 1, now);
            continue;
        }
        ShbKvtFrame f = {0};
        f.type = p->bytes[3];
        f.seq = p->bytes[4];
        f.length = p->bytes[5];
        memcpy(f.payload, p->bytes + 7, f.length);
        drop(p, n, now);
        if (receive)
            receive(ctx, &f);
    }
}
void shb_kvt_poll(ShbKvtParser *p, uint32_t now, ShbKvtReceive r, void *ctx) {
    scan(p, now, r, ctx);
}
void shb_kvt_feed(ShbKvtParser *p, const uint8_t *bytes, size_t n, uint32_t now, ShbKvtReceive r,
                  void *ctx) {
    scan(p, now, r, ctx);
    for (size_t i = 0; i < n; ++i) {
        if (!p->used)
            p->candidate_ms = now;
        p->bytes[p->used++] = bytes[i];
        scan(p, now, r, ctx);
    }
}
