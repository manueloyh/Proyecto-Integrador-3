#ifndef SHB_BOARD_CONFIG_H
#define SHB_BOARD_CONFIG_H
#include "gateway.h"
#include "inputs.h"
#include "dali_manager.h"
#include "dali_rx.h"
#include "dali_timing.h"
#include "knx_mapping.h"
#ifdef SHB_SYNTHETIC_BUILD
#include "bench_config_synthetic.h"
#else
/* Fill after commissioning/bench measurements. Defaults never actuate a bus. */
#define SHB_BENCH_APPROVED 0
static const ShbSlaveConfig shb_board_slaves[2] = {{false, SHB_UNCONFIGURED, {{170, 220, 254}}},
                                                   {false, SHB_UNCONFIGURED, {{170, 220, 254}}}};
static const ShbAdcCalibration shb_board_adc = {0, 0, false};
static const ShbGearProfile shb_board_gear = {false, 0, 0, 0, 0};
static const ShbPhysicalTiming shb_board_timing = {0};
static const ShbKnxMapping shb_board_mapping = {0};
#endif
#endif
