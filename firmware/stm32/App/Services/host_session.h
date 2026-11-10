#ifndef SHB_HOST_SESSION_H
#define SHB_HOST_SESSION_H
#include <stdbool.h>
#include <stdint.h>
/* Logical port only: does not assign wire payloads for reserved KVT TYPE 04/05.
 * correlation is supplied by future negotiated control profile. */
typedef enum { SHB_HOST_OFFLINE, SHB_HOST_WAIT_READY, SHB_HOST_ACTIVE, SHB_HOST_RECOVERING } ShbHostState;
typedef struct { ShbHostState state; uint32_t correlation; } ShbHostSession;
void shb_host_connect(ShbHostSession *session, uint32_t correlation);
bool shb_host_status(ShbHostSession *session, uint32_t correlation, bool ready, bool config_valid);
void shb_host_fault(ShbHostSession *session);
bool shb_host_accepts(const ShbHostSession *session, bool mcu_ready);
#endif
