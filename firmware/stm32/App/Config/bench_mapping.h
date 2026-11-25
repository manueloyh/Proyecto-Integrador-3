#ifndef SHB_BENCH_MAPPING_H
#define SHB_BENCH_MAPPING_H
#include "knx_mapping.h"
/* ETS D4 CH4=A0, CH5=B1; observed2026-11-24. Basic profile only.
 * Brightness/validity/fault GAs remain unconfigured; this is not a board enable. */
static const ShbKnxMapping shb_bench_mapping = {{{true, {2, 14, 3}}, {true, {6, 7, 8}}}};
#endif
