#ifndef SHB_KNX_MAPPING_H
#define SHB_KNX_MAPPING_H
#include "knx_protocol.h"
#include "gateway.h"
#define SHB_GA_UNCONFIGURED 0xffffu
typedef enum {
    SHB_CMD_ONOFF,
    SHB_CMD_BRIGHTNESS,
    SHB_STATE_ONOFF,
    SHB_STATE_BRIGHTNESS,
    SHB_ONOFF_VALID,
    SHB_BRIGHTNESS_VALID,
    SHB_FAULT,
    SHB_OBJECTS
} ShbKnxObject;
typedef struct {
    bool enabled;
    uint16_t ga[SHB_OBJECTS];
} ShbKnxChannel;
typedef struct {
    ShbKnxChannel channel[SHB_SLAVES];
    uint16_t source;
} ShbKnxMapping;
typedef struct {
    uint8_t slave_id, value;
    ShbKnxObject object;
    bool read;
} ShbKnxEvent;
bool shb_knx_mapping_valid(const ShbKnxMapping *mapping);
/* No mutation: caller admits event to Gateway queue, or diagnoses rejection.
 * Read events require a fresh physical query, never immediate desired-state echo. */
bool shb_knx_map(const ShbKnxMapping *mapping, const ShbKnxGroup *group, ShbKnxEvent *out);
#endif
