#ifndef SHB_KNX_TX_H
#define SHB_KNX_TX_H
#include "kvt.h"
#include "knx_protocol.h"
typedef enum { SHB_TX_IDLE, SHB_TX_WAIT, SHB_TX_RECOVER } ShbTxState;
typedef enum { SHB_TX_IGNORED, SHB_TX_POSITIVE, SHB_TX_NEGATIVE, SHB_TX_TIMEOUT } ShbTxResult;
typedef struct {
    ShbTxState state;
    uint8_t next_seq, active_seq;
    uint32_t sent_ms;
} ShbKnxTx;
/* Caller owns writer and must immediately submit immutable encoded frame to DMA.
 * If submission fails, call fault; there is no transparent retransmission. */
bool shb_knx_tx_begin(ShbKnxTx *, const ShbKnxGroup *, bool scaling, uint32_t now,
                      ShbKvtFrame *out);
ShbTxResult shb_knx_tx_confirm(ShbKnxTx *, const ShbKvtFrame *);
ShbTxResult shb_knx_tx_poll(ShbKnxTx *, uint32_t now);
void shb_knx_tx_fault(ShbKnxTx *);
/* Only after a new verified host session, never automatically after timeout. */
void shb_knx_tx_new_session(ShbKnxTx *);
#endif
