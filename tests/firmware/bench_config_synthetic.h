/* LINK/MEMORY TEST ONLY. Not an IEC profile, not a measured board setup.
 * The synthetic build emits no HEX/BIN and must never be flashed. */
#define SHB_BENCH_APPROVED 1
static const ShbSlaveConfig shb_board_slaves[2] = {{true, 7, {{170, 220, 254}}},
                                                   {true, 23, {{170, 220, 254}}}};
static const ShbAdcCalibration shb_board_adc = {100, 3900, false};
static const ShbGearProfile shb_board_gear = {true, 4, 16, 2, 10};
static const ShbPhysicalTiming shb_board_timing = {
    true, {350, 480, 1920}, 15834, 3000, 12000, 25000, 3000, 3000, 3000};
static const ShbKnxMapping shb_board_mapping = {0};
