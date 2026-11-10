#ifndef SHB_DALI_MANAGER_H
#define SHB_DALI_MANAGER_H
#include "dali_pending.h"
#include "dali_protocol.h"
/* Driver owns frame timing, reception windows, bus quiet and recovery guards.
 * start returns false while guard/bus is busy; no transmission has then begun. */
typedef enum { SHB_BUS_BUSY, SHB_BUS_DONE, SHB_BUS_SILENT, SHB_BUS_ERROR } ShbBusPoll;
typedef struct {
    void *context;
    bool (*start)(void *, const uint8_t frame[2], bool response, uint32_t now_ms);
    ShbBusPoll (*poll)(void *, uint32_t now_ms, uint8_t *answer);
} ShbDaliPort;
typedef struct {
    bool selected;
    uint8_t lamp_on_mask, fade_mask, fault_mask;
    uint16_t fade_poll_ms;
} ShbGearProfile;
typedef enum {
    SHB_DALI_SUCCESS,
    SHB_DALI_NO_ANSWER,
    SHB_DALI_IO,
    SHB_DALI_DEADLINE,
    SHB_DALI_MISMATCH,
    SHB_DALI_SUPERSEDED,
    SHB_DALI_CONFIG
} ShbDaliReason;
typedef struct {
    ShbDaliWork work;
    bool initialization, status_valid, on_valid, on, level_valid;
    uint8_t status, level;
    uint32_t timestamp_ms;
    ShbDaliReason reason;
} ShbDaliResult;
typedef enum { SHB_DM_IDLE, SHB_DM_ACTION, SHB_DM_STATUS, SHB_DM_LEVEL } ShbDaliStage;
typedef struct {
    ShbDaliPending pending;
    ShbSlaveConfig config[2];
    ShbGearProfile profile;
    ShbDaliPort port;
    ShbDaliWork active;
    ShbDaliResult result;
    ShbDaliStage stage;
    uint8_t init_index, init_done_mask, init_failed_mask, attempts;
    uint32_t wait_since_ms;
    uint16_t wait_ms;
    bool started, initializing, result_ready, initialization_started;
} ShbDaliManager;
bool shb_dali_manager_init(ShbDaliManager *, const ShbSlaveConfig[2], ShbGearProfile, ShbDaliPort);
bool shb_dali_manager_action(ShbDaliManager *, ShbActuation, uint32_t now);
bool shb_dali_manager_query(ShbDaliManager *, ShbActuation, uint32_t query_id, uint32_t now);
void shb_dali_manager_poll(ShbDaliManager *, uint32_t now);
/* Consume exactly once; caller must transfer result reliably before advancing. */
bool shb_dali_manager_result(ShbDaliManager *, ShbDaliResult *out);
bool shb_dali_manager_ready(const ShbDaliManager *);
#endif
