#ifndef SHB_APP_TASKS_H
#define SHB_APP_TASKS_H
#include "gateway.h"
#include "dali_executor.h"
#include "local_inputs.h"
typedef struct {
    uint32_t version,iterations[4],queue_full[3],queue_peak[3],stack_free[4];
    uint32_t ready_mask,host_online,host_epoch,invalid_frames,tx_timeouts,tx_negative;
    uint32_t dali_operations,dali_expired,stale_results,feedback_dropped,commands_rejected;
    uint32_t dali_last_result[2],dali_phase[2],dali_faults[2];
    uint32_t panic,init_done_mask,init_failed_mask;
} ShbRtosStatus;
extern volatile ShbRtosStatus g_shb_rtos;
extern ShbGateway g_shb_gateway; /* Debug observation only; Task_Gateway owns it. */
void shb_tasks_init(void);
void shb_tasks_start(void);
/* Finite production iterations also exercised by native scheduler/queue doubles. */
void shb_inputs_step(uint32_t now);
void shb_knx_step(uint32_t now);
void shb_gateway_step(uint32_t now);
void shb_dali_step_task(uint32_t now);
#endif
