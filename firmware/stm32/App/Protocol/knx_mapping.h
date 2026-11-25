#ifndef SHB_KNX_MAPPING_H
#define SHB_KNX_MAPPING_H
#include "knx_protocol.h"
#define SHB_CHANNELS 2u
#define SHB_GA_UNCONFIGURED 0xffffu
typedef enum { SHB_CMD_ONOFF, SHB_CMD_RELATIVE, SHB_STATE_ONOFF, SHB_OBJECTS } ShbKnxObject;
typedef struct { bool enabled; uint16_t ga[SHB_OBJECTS]; } ShbKnxChannel;
typedef struct { ShbKnxChannel channel[SHB_CHANNELS]; } ShbKnxMapping;
typedef struct { uint8_t channel, value; ShbKnxObject object; bool read; } ShbKnxEvent;
bool shb_knx_mapping_valid(const ShbKnxMapping *mapping);
bool shb_knx_map(const ShbKnxMapping *mapping, const ShbKnxGroup *group, ShbKnxEvent *out);
#endif
