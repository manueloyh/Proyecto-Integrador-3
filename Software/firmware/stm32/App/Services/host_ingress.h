#ifndef SHB_HOST_INGRESS_H
#define SHB_HOST_INGRESS_H
#include "gateway.h"
#include "knx_mapping.h"
#include "kvt.h"
/* READY is an injected logical gate; the binary session contract is not implemented. */
ShbResult shb_host_command(ShbGateway *gateway, const ShbKnxMapping *mapping,
                           const ShbKvtFrame *frame, uint32_t now, ShbKnxEvent *query);
/* Call after a valid DALI observation. Response requires a fresh query owned by
 * orchestration, not merely a cached desired/sent value. source must match tunnel IA. */
bool shb_host_onoff(const ShbGateway *gateway, const ShbKnxMapping *mapping, uint8_t channel,
                     uint16_t source, uint8_t sequence, bool response, ShbKvtFrame *out);
#endif
