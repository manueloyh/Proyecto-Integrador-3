#ifndef SHB_KVT_H
#define SHB_KVT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define SHB_KVT_PAYLOAD 32u
#define SHB_KVT_FRAME 41u
typedef struct {
    uint8_t type, seq, length, payload[SHB_KVT_PAYLOAD];
} ShbKvtFrame;
typedef void (*ShbKvtReceive)(void *context, const ShbKvtFrame *frame);
typedef struct {
    uint8_t bytes[SHB_KVT_FRAME];
    size_t used;
    uint32_t candidate_ms;
    uint32_t invalid, timeouts;
} ShbKvtParser;
uint16_t shb_kvt_crc(const uint8_t *data, size_t length);
size_t shb_kvt_encode(const ShbKvtFrame *frame, uint8_t out[SHB_KVT_FRAME]);
/* TYPE/sense/TP validation belongs to application, after CRC. Callback receives
 * a temporary frame: copy it before returning; must not reenter parser. */
void shb_kvt_feed(ShbKvtParser *parser, const uint8_t *bytes, size_t length, uint32_t now_ms,
                  ShbKvtReceive receive, void *context);
void shb_kvt_poll(ShbKvtParser *parser, uint32_t now_ms, ShbKvtReceive receive, void *context);
void shb_kvt_reset(ShbKvtParser *parser);
#endif
