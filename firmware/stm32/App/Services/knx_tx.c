#include "knx_tx.h"
#include <string.h>
bool shb_knx_tx_begin(ShbKnxTx *tx, const ShbKnxGroup *group, bool scaling, uint32_t now,
                      ShbKvtFrame *out) {
    if (tx->state != SHB_TX_IDLE || !out)
        return false;
    uint8_t tp[10];
    size_t n = shb_knx_encode(group, scaling, tp);
    if (!n)
        return false;
    memset(out, 0, sizeof(*out));
    out->type = 2;
    out->seq = tx->next_seq++;
    out->length = (uint8_t)n;
    memcpy(out->payload, tp, n);
    tx->active_seq = out->seq;
    tx->sent_ms = now;
    tx->state = SHB_TX_WAIT;
    return true;
}
ShbTxResult shb_knx_tx_confirm(ShbKnxTx *tx, const ShbKvtFrame *frame) {
    if (tx->state != SHB_TX_WAIT || frame->type != 3 || frame->length != 1 ||
        frame->seq != tx->active_seq || frame->payload[0] > 2)
        return SHB_TX_IGNORED;
    if (frame->payload[0] == 2) {
        tx->state = SHB_TX_RECOVER;
        return SHB_TX_TIMEOUT;
    }
    tx->state = SHB_TX_IDLE;
    return frame->payload[0] == 0 ? SHB_TX_POSITIVE : SHB_TX_NEGATIVE;
}
ShbTxResult shb_knx_tx_poll(ShbKnxTx *tx, uint32_t now) {
    if (tx->state == SHB_TX_WAIT && (uint32_t)(now - tx->sent_ms) >= 8000) {
        tx->state = SHB_TX_RECOVER;
        return SHB_TX_TIMEOUT;
    }
    return SHB_TX_IGNORED;
}
void shb_knx_tx_fault(ShbKnxTx *tx) {
    tx->state = SHB_TX_RECOVER;
}
void shb_knx_tx_new_session(ShbKnxTx *tx) {
    tx->state = SHB_TX_IDLE;
}
