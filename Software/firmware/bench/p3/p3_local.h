#ifndef SHB_P3_LOCAL_H
#define SHB_P3_LOCAL_H
#include "p3.h"
#include "p3_pot.h"
#define P3_LOCAL_LEVEL_MAX 254u
#define P3_LOCAL_FADE_CODE 1u /* Shortest nonzero standard fade: nominal 0.707 s. */
#define P3_LOCAL_DEBOUNCE_MS 30u
#define P3_LOCAL_UPDATE_MS 50u
#define P3_LOCAL_VERIFY_IDLE_MS 100u
#define P3_LOCAL_POLL_MS 1000u
#define P3_LOCAL_HISTORY 8u
#define P3_LOCAL_CHANNELS 2u
/* Each switch selects a gear for editing; release retains the target level. */
typedef enum { LOCAL_START_OFF, LOCAL_PROFILE, LOCAL_WAIT_RELEASE,
               LOCAL_ACTIVE, LOCAL_STOPPED } P3LocalPhase;
typedef struct { uint32_t ms, requested, sent, actual, status, result; } P3LocalReading;
typedef struct {
    uint32_t version, address, phase, stop;
    uint32_t raw_closed, stable_closed, candidate_closed, candidate_since_ms, released, samples;
    uint32_t minimum, maximum, on_level, requested, sent, actual, output_matches;
    uint32_t gear_status, fade_time_rate, last_result, updates, polls, faults;
    uint32_t last_io_ms, next_io_ms, history_count, history_next;
    P3LocalReading history[P3_LOCAL_HISTORY];
    uint32_t fade_code, fade_result, fade_attempted, fade_before;
    /* Single SysTick producer publishes an input snapshot, never a bus request. */
    uint32_t selected, edit_position, edit_off, edit_valid, edit_revision, applied_revision;
    uint32_t last_observed_ms;
} P3Local;
extern volatile P3Local g_p3_local[P3_LOCAL_CHANNELS];
void p3_local_init(volatile P3Local *, uint32_t now, unsigned address);
/* At 5-ms cadence from SysTick; no bus waits or GPIO writes. */
void p3_local_sample(volatile P3Local *, uint32_t now, bool closed);
/* Only the foreground owns the DALI exchanges. */
void p3_local_step(volatile P3Local *, P3Port, volatile P3Mailbox *);
void p3_local_service(volatile P3Local channels[P3_LOCAL_CHANNELS], P3Port, volatile P3Mailbox *);
#endif
