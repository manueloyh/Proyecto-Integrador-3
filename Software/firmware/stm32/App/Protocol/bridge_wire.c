#include "bridge_wire.h"
#include "kvt.h"
#include <string.h>

static void store32(uint8_t *out, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) out[i] = (uint8_t)(value >> (i * 8u));
}
static uint32_t load32(const uint8_t *bytes) {
    uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i) value |= (uint32_t)bytes[i] << (i * 8u);
    return value;
}
size_t shb_bridge_encode(const ShbBridgeFrame *frame, uint8_t out[SHB_BRIDGE_FRAME]) {
    if (!frame || !out || frame->length > SHB_BRIDGE_PAYLOAD) return 0;
    out[0] = 0x53; out[1] = 0x42; out[2] = 1; out[3] = frame->operation;
    store32(out + 4, frame->sequence);
    store32(out + 8, frame->session);
    out[12] = frame->length;
    memcpy(out + 13, frame->payload, frame->length);
    size_t length = 15u + frame->length;
    uint16_t crc = shb_kvt_crc(out + 2, length - 4u);
    out[length - 2] = (uint8_t)crc;
    out[length - 1] = (uint8_t)(crc >> 8);
    return length;
}
static void drop(ShbBridgeParser *parser, uint32_t now) {
    memmove(parser->bytes, parser->bytes + 1, --parser->used);
    parser->started_ms = now;
}
bool shb_bridge_feed(ShbBridgeParser *parser, uint8_t byte, uint32_t now,
                     ShbBridgeFrame *frame) {
    if (parser->used && now - parser->started_ms >= 200u) parser->used = 0;
    if (!parser->used) parser->started_ms = now;
    parser->bytes[parser->used++] = byte;
    while (parser->used) {
        if (parser->bytes[0] != 0x53 ||
            (parser->used >= 2 && parser->bytes[1] != 0x42) ||
            (parser->used >= 3 && parser->bytes[2] != 1) ||
            (parser->used >= 13 && parser->bytes[12] > SHB_BRIDGE_PAYLOAD)) {
            ++parser->invalid; drop(parser, now); continue;
        }
        if (parser->used < 13) return false;
        size_t length = 15u + parser->bytes[12];
        if (parser->used < length) return false;
        uint16_t crc = (uint16_t)(parser->bytes[length - 2] |
                                 (uint16_t)parser->bytes[length - 1] << 8);
        if (crc != shb_kvt_crc(parser->bytes + 2, length - 4u)) {
            ++parser->invalid; drop(parser, now); continue;
        }
        frame->operation = parser->bytes[3];
        frame->sequence = load32(parser->bytes + 4);
        frame->session = load32(parser->bytes + 8);
        frame->length = parser->bytes[12];
        memcpy(frame->payload, parser->bytes + 13, frame->length);
        memmove(parser->bytes, parser->bytes + length, parser->used - length);
        parser->used -= length;
        parser->started_ms = now;
        return true;
    }
    return false;
}
