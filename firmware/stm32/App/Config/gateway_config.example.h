#ifndef SHB_GATEWAY_CONFIG_EXAMPLE_H
#define SHB_GATEWAY_CONFIG_EXAMPLE_H
#include "gateway.h"
/* Disabled deliberately: copy to board-specific configuration after commissioning.
 * 170/220/254 are initial laboratory levels, not calibrated luminous percentages. */
static const ShbSlaveConfig shb_example_slaves[SHB_SLAVES] = {
    {false, SHB_UNCONFIGURED, {{170, 220, 254}}},
    {false, SHB_UNCONFIGURED, {{170, 220, 254}}}
};
#endif
