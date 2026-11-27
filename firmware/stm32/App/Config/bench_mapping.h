#ifndef SHB_BENCH_MAPPING_H
#define SHB_BENCH_MAPPING_H
#include "knx_mapping.h"
/* ETS D4 CH4=A0, CH5=B1; observed2026-11-24. Basic profile only.
 * Brightness/validity/fault GAs remain unconfigured; this is not a board enable. */
/* Explicit KV button policy (ADR0008): nonzero direction starts a bounded
 * full-range motion;00/08 stop. Set0 for finite DPT3 step distances. The pure
 * gateway_relative API and received KNX payload keep their original meaning. */
#ifndef SHB_KNX_VIRTUAL_HOLD_DIMMING
#define SHB_KNX_VIRTUAL_HOLD_DIMMING 1
#endif
static const ShbKnxMapping shb_bench_mapping = {{{true, {2, 14, 3}}, {true, {6, 7, 8}}}};
#endif
