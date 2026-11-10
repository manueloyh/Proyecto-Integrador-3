#include "host_ingress.h"
ShbIngressResult shb_host_command(const ShbHostSession *s, bool ready, const ShbKnxMapping *m,
                                  const ShbKvtFrame *f, ShbKnxEvent *out) {
    if (!shb_host_accepts(s, ready))
        return SHB_INGRESS_NOT_READY;
    if (f->type != 1)
        return SHB_INGRESS_TYPE;
    ShbKnxGroup group;
    if (!shb_knx_decode(f->payload, f->length, &group))
        return SHB_INGRESS_TP;
    if (!shb_knx_map(m, &group, out))
        return SHB_INGRESS_MAPPING;
    return SHB_INGRESS_OK;
}
