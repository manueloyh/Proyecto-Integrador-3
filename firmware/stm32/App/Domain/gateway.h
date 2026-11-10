#ifndef SHB_GATEWAY_H
#define SHB_GATEWAY_H
#include "brightness.h"
#define SHB_SLAVES 2u
#define SHB_UNCONFIGURED 0xffu
typedef enum { SHB_PHYSICAL, SHB_KNX } ShbSource;
typedef enum { SHB_IDLE, SHB_PENDING, SHB_VERIFIED, SHB_FAILED } ShbOperation;
typedef struct {
    bool enabled;
    uint8_t short_address;
    ShbBrightness brightness;
} ShbSlaveConfig;
typedef struct {
    bool desired_on;
    uint8_t desired_percent, target_level;
    ShbBand desired_band;
    ShbSource source;
    uint32_t revision, operation_id;
    bool on_valid, level_valid, observed_on;
    uint8_t observed_level;
    uint32_t observed_at_ms, observed_revision;
    ShbOperation operation;
} ShbSlaveState;
typedef struct {
    ShbSlaveConfig config[SHB_SLAVES];
    ShbSlaveState slave[SHB_SLAVES];
    bool ready;
    uint8_t physical_reference;
    ShbBand physical_band;
} ShbGateway;
typedef struct {
    uint8_t slave_id, short_address, level;
    uint32_t revision, operation_id;
} ShbActuation;
bool shb_gateway_init(ShbGateway *g, const ShbSlaveConfig config[SHB_SLAVES], uint8_t pot);
/* READY must be set by orchestration only after bounded INIT_OFF attempts. */
bool shb_gateway_onoff(ShbGateway *g, uint8_t id, bool on);
bool shb_gateway_toggle(ShbGateway *g, uint8_t id);
bool shb_gateway_brightness(ShbGateway *g, uint8_t id, uint8_t percent);
bool shb_gateway_pot(ShbGateway *g, uint8_t percent, ShbBand stabilized_band);
/* Snapshot only. Queue owner tracks submitted revision; no callbacks/cross-task reads. */
bool shb_gateway_target(const ShbGateway *g, uint8_t id, ShbActuation *out);
/* false = obsolete result, no state changed. Result identifies exact actuation. */
bool shb_gateway_result(ShbGateway *g, const ShbActuation *request, bool on_valid, bool on,
                        bool level_valid, uint8_t level, uint32_t now);
#endif
