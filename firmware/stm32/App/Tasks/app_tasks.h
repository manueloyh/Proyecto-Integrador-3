#ifndef SHB_APP_TASKS_H
#define SHB_APP_TASKS_H
#include <stdint.h>
typedef struct {
    volatile uint32_t configuration_invalid, input_event_loss, result_event_loss;
    volatile uint32_t host_frames_rejected, uart_discontinuities, dali_results;
    volatile uint32_t query_rejected;
    volatile uint32_t queue_high_water[3], stack_free_words[4];
    volatile uint8_t ready, init_done_mask, init_failed_mask;
} ShbApplicationDiagnostics;
extern ShbApplicationDiagnostics shb_app_diagnostics;
void shb_tasks_start(void);
#endif
