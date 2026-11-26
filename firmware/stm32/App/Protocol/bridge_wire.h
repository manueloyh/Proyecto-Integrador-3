#ifndef SHB_BRIDGE_WIRE_H
#define SHB_BRIDGE_WIRE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define SHB_BRIDGE_PAYLOAD 64u
#define SHB_BRIDGE_FRAME 79u
typedef struct {
    uint8_t operation;
    uint32_t sequence, session;
    uint8_t length, payload[SHB_BRIDGE_PAYLOAD];
} ShbBridgeFrame;
typedef struct {
    uint8_t bytes[SHB_BRIDGE_FRAME];
    size_t used;
    uint32_t started_ms, invalid;
} ShbBridgeParser;
size_t shb_bridge_encode(const ShbBridgeFrame *frame, uint8_t out[SHB_BRIDGE_FRAME]);
bool shb_bridge_feed(ShbBridgeParser *parser, uint8_t byte, uint32_t now,
                     ShbBridgeFrame *frame);
#endif
