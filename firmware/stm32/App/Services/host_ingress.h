#ifndef SHB_HOST_INGRESS_H
#define SHB_HOST_INGRESS_H
#include "host_session.h"
#include "knx_mapping.h"
#include "kvt.h"
typedef enum {
    SHB_INGRESS_OK,
    SHB_INGRESS_NOT_READY,
    SHB_INGRESS_TYPE,
    SHB_INGRESS_TP,
    SHB_INGRESS_MAPPING
} ShbIngressResult;
/* Task_KNX entry after CRC: no application command from reserved TYPE 04/05.
 * Does not enqueue/retry: queue admission and loss accounting belong to task. */
ShbIngressResult shb_host_command(const ShbHostSession *session, bool mcu_ready,
                                  const ShbKnxMapping *mapping, const ShbKvtFrame *frame,
                                  ShbKnxEvent *out);
#endif
