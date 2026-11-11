#ifndef SHB_P3_H
#define SHB_P3_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define P3_MAGIC 0x50334431u
#define P3_COMMAND_BASE 0xc0de0000u
#define P3_DEADLINE_MS 120000u
#define P3_FRAME_HALVES 38u
/* Results describe communication, never LED temperature/light output. */
typedef enum {
    P3_NOT_RUN, P3_OK, P3_NO_REPLY, P3_BAD_REPLY, P3_IO_ERROR,
    P3_DEADLINE, P3_VERIFY_FAILED, P3_MULTIPLE, P3_BAD_COMMAND
} P3Result;
typedef enum { P3_BOOT, P3_WAITING, P3_BUSY, P3_DONE, P3_FAILED, P3_CLOCK_FAULT } P3State;
typedef enum { P3_SILENT, P3_ANSWER, P3_CORRUPT, P3_TRANSPORT_ERROR } P3Wire;
typedef struct { uint16_t us; uint8_t high; } P3Edge;
typedef struct {
    uint32_t magic, version, command, state, result;
    uint32_t last_tx, last_rx, frames, answers, present_lo, present_hi;
    uint32_t random_address, old_short, new_short, verified, elapsed_ms;
    uint32_t dma_errors, rx_errors, clock_hz, device_id, flash_kib, run_id;
} P3Mailbox;
_Static_assert(sizeof(P3Mailbox) == 88, "P3 SWD mailbox ABI size");
_Static_assert(offsetof(P3Mailbox, command) == 8, "P3 SWD command offset");
typedef struct {
    void *context;
    P3Wire (*exchange)(void *, uint16_t frame, bool response, uint8_t *answer);
    uint32_t (*millis)(void *);
    bool (*wait_ms)(void *, uint32_t);
} P3Port;
void p3_encode(uint16_t frame, uint32_t out[P3_FRAME_HALVES]);
bool p3_decode(const P3Edge *, size_t count, uint16_t now, uint8_t *answer);
P3Result p3_execute(P3Port, volatile P3Mailbox *, uint32_t operation);
#endif
