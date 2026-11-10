#ifndef SHB_DALI_PENDING_H
#define SHB_DALI_PENDING_H
#include "gateway.h"
/* Owner: future Task_DALI only. Not a thread-safe RTOS queue. Clock intervals
 * must be < 2^31 ms and poll service continuous across uint32 wrap. */
typedef enum { SHB_WORK_ACTUATE, SHB_WORK_QUERY } ShbWorkKind;
typedef struct {
    ShbWorkKind kind;
    ShbActuation target;
    uint32_t query_id, admitted_ms;
} ShbDaliWork;
typedef struct {
    ShbDaliWork action[2], query[2];
    bool has_action[2], has_query[2];
    bool busy;
    uint8_t next_slave;
} ShbDaliPending;
typedef enum { SHB_NO_WORK, SHB_WORK_AVAILABLE, SHB_WORK_EXPIRED } ShbTake;
/* Latest absolute actuation replaces pending only; active transaction is external.
 * Replacement never resets the original residence deadline (prevents starvation). */
bool shb_pending_action(ShbDaliPending *p, ShbActuation target, uint32_t now);
/* One committed query per slave; caller retains additional query contexts. */
bool shb_pending_query(ShbDaliPending *p, ShbActuation target, uint32_t query_id, uint32_t now);
/* Query first at next bus boundary, rotating slave selection. Expired work is
 * returned explicitly for fault reporting; no bus access. */
ShbTake shb_pending_take(ShbDaliPending *p, uint32_t now, ShbDaliWork *out);
void shb_pending_complete(ShbDaliPending *p);
#endif
