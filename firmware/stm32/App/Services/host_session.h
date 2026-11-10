#ifndef SHB_HOST_SESSION_H
#define SHB_HOST_SESSION_H
#include <stdbool.h>
#include <stdint.h>
/* Logical counterpart of Python HostSession; no TYPE 04/05 codec.
 * Local tokens cannot authenticate or relabel stale wire bytes. */
typedef enum {
    SHB_HOST_OFFLINE,
    SHB_HOST_SYNCHRONIZING,
    SHB_HOST_WAIT_READY,
    SHB_HOST_ACTIVE,
    SHB_HOST_RECOVERING
} ShbHostState;
typedef struct {
    uint32_t context, correlation;
} ShbStatusQuery;
typedef struct {
    bool ready;
    uint8_t init_done_mask, init_failed_mask, config_valid_mask;
    uint32_t faults;
} ShbStatusSnapshot;
typedef struct {
    ShbHostState state;
    uint32_t context, correlation, started_ms, timeout_ms;
    bool query_pending;
    ShbStatusSnapshot snapshot;
} ShbHostSession;
bool shb_host_begin(ShbHostSession *, uint32_t now, uint32_t ready_timeout_ms);
bool shb_host_next_query(ShbHostSession *, uint32_t now, ShbStatusQuery *);
/* True only when this exact pending reply activates the gate. INITIALIZING or
 * incomplete configuration consume a reply without activating, like Python. */
bool shb_host_status(ShbHostSession *, ShbStatusQuery, ShbStatusSnapshot, uint32_t now);
void shb_host_poll(ShbHostSession *, uint32_t now);
void shb_host_fault(ShbHostSession *);
void shb_host_close(ShbHostSession *);
bool shb_host_accepts(const ShbHostSession *, bool mcu_ready);
#endif
