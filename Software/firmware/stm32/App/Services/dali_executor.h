#ifndef SHB_DALI_EXECUTOR_H
#define SHB_DALI_EXECUTOR_H
#include "gateway.h"
#include "p3.h"
#define SHB_DALI_MAX_AGE_MS 2000u
#define SHB_DALI_OPERATION_MS 1000u
typedef enum { SHB_DALI_NONE,SHB_DALI_PROFILE,SHB_DALI_SENT,SHB_DALI_OBSERVED,SHB_DALI_FAULT } ShbDaliEventKind;
typedef struct {
    ShbDaliEventKind kind; ShbActuation request;
    uint32_t result,minimum,maximum,actual,status; bool queried;
} ShbDaliEvent;
typedef struct {
    uint8_t phase; bool fade_attempted,pending,monitor,query,verified;
    uint32_t retry_ms,admitted_ms,sent_ms,last_check_ms;
    ShbActuation latest,sent;
} ShbDaliChannel;
typedef struct {
    P3Port wire; P3Mailbox box; ShbDaliChannel channel[2];
    uint8_t cursor; uint32_t operation_started,operations,expired;
    bool operation_active;
} ShbDaliExecutor;
void shb_dali_init(ShbDaliExecutor *,P3Port);
bool shb_dali_submit(ShbDaliExecutor *,ShbActuation,uint32_t now);
bool shb_dali_query(ShbDaliExecutor *,ShbActuation);
/* One bounded operation, one owner. The port may yield while HW transmits/captures. */
bool shb_dali_step(ShbDaliExecutor *,uint32_t now,ShbDaliEvent *);
#endif
