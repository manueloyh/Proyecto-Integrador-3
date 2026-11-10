#ifndef SHB_KNX_FEEDBACK_H
#define SHB_KNX_FEEDBACK_H
#include "knx_mapping.h"
typedef struct {
    ShbKnxGroup group[5];
    bool scaling[5];
    uint8_t count;
} ShbFeedback;
/* Coalesced group reads: bits correspond to ShbKnxObject; zero = publication. */
bool shb_feedback_build_mask(const ShbKnxMapping *, const ShbSlaveConfig *, const ShbSlaveState *,
                             uint8_t slave, bool fault, uint8_t read_mask, ShbFeedback *out);
/* read=false: final publication; read=true: response to requested state object.
 * Flags precede values. No invalid numeric value is emitted. No desired echo. */
bool shb_feedback_build(const ShbKnxMapping *, const ShbSlaveConfig *, const ShbSlaveState *,
                        uint8_t slave, bool fault, bool read, ShbKnxObject requested,
                        ShbFeedback *out);
#endif
