#ifndef SHB_HOST_CONTROL_H
#define SHB_HOST_CONTROL_H
#include "bridge_wire.h"
#include "kvt.h"
#define SHB_HOST_LEASE_MS 3000u
#define SHB_CONTROL_STATUS_BYTES 19u
/* ADR0007: profile1, STATUS QUERY/HELLO/CLOSE/ACTIVATE, separate from KVT data. */
enum { SHB_HOST_BAD_REQUEST=1, SHB_HOST_NOT_READY, SHB_HOST_SESSION,
       SHB_HOST_BUSY, SHB_HOST_SEQUENCE, SHB_HOST_TX_UNCERTAIN,
       SHB_HOST_DISCONNECTED, SHB_HOST_LEASE_EXPIRED };
typedef struct { uint8_t done,failed,config; uint32_t faults; } ShbHostSnapshot;
typedef struct {
    uint32_t epoch,last_sequence,last_seen_ms,errors;
    uint16_t source;
    uint8_t error,rx_length,tx_length;
    bool opened,enabled;
    uint8_t rx[SHB_KVT_FRAME],tx[SHB_KVT_FRAME];
    ShbHostSnapshot status;
} ShbHostControl;
void shb_control_init(ShbHostControl *);
void shb_control_tick(ShbHostControl *,uint32_t now,ShbHostSnapshot);
void shb_control_abort(ShbHostControl *,uint8_t error);
bool shb_control_online(const ShbHostControl *);
bool shb_control_decode(const uint8_t *,size_t,ShbKvtFrame *);
void shb_control_exchange(ShbHostControl *,const ShbBridgeFrame *,uint32_t now,ShbBridgeFrame *);
size_t shb_control_read(ShbHostControl *,uint8_t *,size_t);
bool shb_control_write(ShbHostControl *,const uint8_t *,size_t);
#endif
