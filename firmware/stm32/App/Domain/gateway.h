#ifndef SHB_GATEWAY_H
#define SHB_GATEWAY_H
#include "brightness.h"
#define SHB_CHANNELS 2u
#define SHB_TARGET_INTERVAL_MS 50u
#define SHB_RELATIVE_TRAVEL_MS 4000u
/* One Gateway owner. These are typed messages, never wire structs. */
typedef enum { SHB_OK, SHB_LOCAL_PRIORITY, SHB_NOT_READY, SHB_HOST_OFFLINE,
               SHB_INVALID, SHB_STALE, SHB_QUERY_REQUIRED, SHB_UNSUPPORTED } ShbResult;
typedef enum { SHB_PENDING, SHB_VERIFIED, SHB_FAILED } ShbOperation;
typedef struct { bool enabled; uint8_t address, minimum, maximum; } ShbChannelConfig;
typedef struct {
    uint32_t sequence;
    uint16_t position;
    bool selected, edit_valid, off;
} ShbLocalEdit;
typedef struct { uint8_t channel, address, level; uint32_t revision; } ShbActuation;
typedef struct {
    bool ready, initializing, selected, local_seen, sent_valid, on_valid, level_valid;
    bool observed_on, relative_active;
    uint8_t target, recall, sent;
    uint16_t position, observed_level, relative_start, relative_end;
    uint32_t revision, sent_revision, local_sequence, last_sent_ms, observed_revision, observed_ms;
    uint32_t relative_started_ms, relative_duration_ms;
    ShbOperation operation;
} ShbChannelState;
typedef struct {
    bool configured, host_active;
    uint32_t relative_travel_ms;
    ShbChannelConfig config[SHB_CHANNELS];
    ShbChannelState channel[SHB_CHANNELS];
} ShbGateway;
bool shb_gateway_init(ShbGateway *gateway, const ShbChannelConfig config[SHB_CHANNELS], uint32_t travel_ms);
/* Configure one channel from a successfully queried physical profile. Resets only it. */
bool shb_gateway_configure(ShbGateway *, uint8_t channel, ShbChannelConfig);
/* Closing the session freezes KNX ramps; no queued replay. Local control remains. */
void shb_gateway_host(ShbGateway *gateway, bool active, uint32_t now);
/* Producer supplies the armed/debounced selection and frozen final edit at release.
 * sequence must be ordered modulo32bits with fewer than2^31 outstanding events. */
ShbResult shb_gateway_local(ShbGateway *gateway, uint8_t channel, const ShbLocalEdit *edit);
ShbResult shb_gateway_onoff(ShbGateway *gateway, uint8_t channel, bool on, uint32_t now);
ShbResult shb_gateway_relative(ShbGateway *gateway, uint8_t channel, uint8_t value, uint32_t now);
void shb_gateway_tick(ShbGateway *gateway, uint32_t now);
/* Snapshot pending output; caller serializes bus and preserves its transaction token. */
bool shb_gateway_target(const ShbGateway *gateway, uint8_t channel, uint32_t now, ShbActuation *out);
bool shb_gateway_sent(ShbGateway *gateway, const ShbActuation *request, uint32_t now);
/* Only current pending revisions may update observation. Successful startup OFF
 * verification enables that channel; failure leaves the other channel independent. */
bool shb_gateway_observe(ShbGateway *gateway, const ShbActuation *request,
                         bool on_valid, bool on, bool level_valid, uint16_t level, uint32_t now);
void shb_gateway_recover(ShbGateway *gateway, uint8_t channel);
#endif
