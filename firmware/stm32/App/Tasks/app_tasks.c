#include "app_tasks.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "board.h"
#include "gateway.h"
#include "inputs.h"
#include "host_ingress.h"
#include "knx_feedback.h"
#include "knx_tx.h"
#include <string.h>

typedef enum {
    EV_INPUT,
    EV_COMMAND,
    EV_READ,
    EV_RESULT,
    EV_ACTION,
    EV_QUERY,
    EV_FEEDBACK
} EventKind;
typedef struct {
    uint8_t kind, producer;
    uint32_t admitted_ms;
    union {
        struct {
            uint8_t toggles, percent, band, pot_changed, initialized;
        } input;
        struct {
            uint8_t slave, value, object;
            uint32_t query;
        } command;
        struct {
            uint32_t revision, operation, query, now;
            uint8_t slave, level, status, flags, reason, initialization;
        } result;
        ShbActuation action;
        struct {
            ShbActuation target;
            uint32_t query;
        } query;
        struct {
            uint32_t query;
            uint8_t slave, flags, level, reason, object;
        } feedback;
    } data;
} Event;
_Static_assert(sizeof(Event) <= 32, "Update RAM budget before growing events");
static StaticQueue_t queue_control[3];
static uint8_t gateway_storage[24 * sizeof(Event)], dali_storage[16 * sizeof(Event)],
    knx_storage[16 * sizeof(Event)];
static QueueHandle_t qGatewayEvents, qDaliEvents, qKNXEvents;
static StaticTask_t task_control[4], idle_control;
static StackType_t stacks_dali[384], stacks_gateway[256], stacks_inputs[192], stacks_knx[384],
    idle_stack[128];
static uint8_t gateway_used[4], dali_used;
static const uint8_t gateway_limit[4] = {4, 8, 8, 4};
ShbApplicationDiagnostics shb_app_diagnostics;
static ShbKvtParser host_parser;
static ShbHostSession host_session;
static ShbKnxTx host_tx;
static ShbGateway gateway;
static ShbDaliManager manager;

static void high_water(unsigned id, QueueHandle_t q) {
    uint32_t n = (uint32_t)uxQueueMessagesWaiting(q);
    if (n > shb_app_diagnostics.queue_high_water[id])
        shb_app_diagnostics.queue_high_water[id] = n;
}
static bool to_gateway(Event *e) {
    uint8_t id = e->producer;
    bool admitted = false;
    configASSERT(id < 4);
    taskENTER_CRITICAL();
    if (gateway_used[id] < gateway_limit[id]) {
        ++gateway_used[id];
        admitted = true;
    }
    taskEXIT_CRITICAL();
    if (!admitted)
        return false;
    if (xQueueSend(qGatewayEvents, e, 0) != pdPASS) {
        taskENTER_CRITICAL();
        --gateway_used[id];
        taskEXIT_CRITICAL();
        return false;
    }
    high_water(0, qGatewayEvents);
    return true;
}
static bool to_dali(const Event *e) {
    taskENTER_CRITICAL();
    bool allowed = dali_used < 4;
    if (allowed)
        ++dali_used;
    taskEXIT_CRITICAL();
    if (!allowed)
        return false;
    Event copy = *e;
    copy.admitted_ms = xTaskGetTickCount();
    if (xQueueSend(qDaliEvents, &copy, 0) != pdPASS) {
        taskENTER_CRITICAL();
        --dali_used;
        taskEXIT_CRITICAL();
        return false;
    }
    high_water(1, qDaliEvents);
    return true;
}
static void inputs_task(void *unused) {
    (void)unused;
    ShbSwitch digital[2] = {{0}, {0}};
    ShbAnalog analog;
    bool calibrated = shb_analog_init(&analog, shb_board_adc), reported_initial = false;
    if (!calibrated)
        shb_app_diagnostics.configuration_invalid = 1;
    Event held = {0};
    bool has_held = false;
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        uint16_t adc;
        bool raw[2];
        if (has_held && to_gateway(&held))
            has_held = false;
        if (shb_board_sample(&adc, raw)) {
            Event e = {.kind = EV_INPUT, .producer = 0};
            for (unsigned i = 0; i < 2; ++i)
                if (shb_switch_sample(&digital[i], raw[i]))
                    e.data.input.toggles |= (uint8_t)(1u << i);
            e.data.input.pot_changed = calibrated && shb_analog_sample(&analog, adc);
            e.data.input.percent = analog.percent;
            e.data.input.band = analog.band;
            e.data.input.initialized =
                digital[0].initialized && digital[1].initialized && analog.initialized;
            bool new_initial = e.data.input.initialized && !reported_initial;
            bool needed = new_initial || e.data.input.toggles || e.data.input.pot_changed;
            if (needed) {
                if (has_held) {
                    /* Preserve first event, latch continuity loss; never guess toggle parity. */
                    shb_app_diagnostics.input_event_loss = 1;
                } else if (!to_gateway(&e)) {
                    held = e;
                    has_held = true;
                }
                reported_initial |= new_initial;
            }
        }
        shb_app_diagnostics.stack_free_words[2] = uxTaskGetStackHighWaterMark(NULL);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(20));
    }
}
static void result_event(const ShbDaliResult *r, Event *e) {
    memset(e, 0, sizeof(*e));
    e->kind = EV_RESULT;
    e->producer = 2;
    e->data.result.revision = r->work.target.revision;
    e->data.result.operation = r->work.target.operation_id;
    e->data.result.query = r->work.kind == SHB_WORK_QUERY ? r->work.query_id : 0;
    e->data.result.now = r->timestamp_ms;
    e->data.result.slave = r->work.target.slave_id;
    e->data.result.level = r->level;
    e->data.result.status = r->status;
    e->data.result.flags =
        (uint8_t)((r->on_valid ? 1 : 0) | (r->on ? 2 : 0) | (r->level_valid ? 4 : 0));
    e->data.result.reason = r->reason;
    e->data.result.initialization = r->initialization;
}
static void dali_task(void *unused) {
    (void)unused;
    bool valid =
        SHB_BENCH_APPROVED && shb_dali_timing_valid(&shb_board_timing) &&
        shb_dali_manager_init(&manager, shb_board_slaves, shb_board_gear, shb_board_dali_port());
    if (!valid) {
        shb_app_diagnostics.configuration_invalid = 1;
    }
    Event e, held;
    bool has_held = false;
    ShbDaliResult result;
    TickType_t last_service = xTaskGetTickCount();
    for (;;) {
        TickType_t now = xTaskGetTickCount();
        if (now - last_service >= pdMS_TO_TICKS(20))
            shb_board_bus_lost();
        last_service = now;
        if (has_held && to_gateway(&held))
            has_held = false;
        if (valid && !has_held) {
            if (xQueueReceive(qDaliEvents, &e, 0) == pdPASS) {
                taskENTER_CRITICAL();
                --dali_used;
                taskEXIT_CRITICAL();
                bool admitted =
                    e.kind == EV_ACTION
                        ? shb_dali_manager_action(&manager, e.data.action, e.admitted_ms)
                        : shb_dali_manager_query(&manager, e.data.query.target, e.data.query.query,
                                                 e.admitted_ms);
                if (!admitted) {
                    shb_app_diagnostics.result_event_loss = 1;
                }
            }
            shb_dali_manager_poll(&manager, xTaskGetTickCount());
            if (shb_dali_manager_result(&manager, &result)) {
                result_event(&result, &held);
                has_held = !to_gateway(&held);
                ++shb_app_diagnostics.dali_results;
            }
            shb_app_diagnostics.init_done_mask = manager.init_done_mask;
            shb_app_diagnostics.init_failed_mask = manager.init_failed_mask;
        }
        shb_app_diagnostics.stack_free_words[0] = uxTaskGetStackHighWaterMark(NULL);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
static Event feedback[2];
static Event responses[2];
static uint8_t dirty, dirty_responses;
static bool query_inflight[2];
static uint8_t query_objects[2];
static uint32_t query_id[2];
static void mark_feedback(unsigned id, bool read, uint32_t query, uint8_t objects, uint8_t reason,
                          bool on_valid, bool on, bool level_valid, uint8_t level) {
    Event *e = read ? &responses[id] : &feedback[id];
    memset(e, 0, sizeof(*e));
    e->kind = EV_FEEDBACK;
    e->data.feedback.slave = (uint8_t)id;
    e->data.feedback.query = read ? query : 0;
    e->data.feedback.object = objects;
    e->data.feedback.reason = reason;
    e->data.feedback.level = level;
    e->data.feedback.flags = (uint8_t)((on_valid ? 1 : 0) | (on ? 2 : 0) | (level_valid ? 4 : 0));
    if (read)
        dirty_responses |= (uint8_t)(1u << id);
    else
        dirty |= (uint8_t)(1u << id);
}
static void gateway_task(void *unused) {
    (void)unused;
    bool initialized = false;
    uint32_t submitted[2] = {0, 0};
    Event e;
    for (;;) {
        if (xQueueReceive(qGatewayEvents, &e, pdMS_TO_TICKS(2)) == pdPASS) {
            taskENTER_CRITICAL();
            --gateway_used[e.producer];
            taskEXIT_CRITICAL();
            if (e.kind == EV_INPUT) {
                if ((!initialized || !gateway.ready) && e.data.input.initialized) {
                    initialized =
                        shb_gateway_init(&gateway, shb_board_slaves, e.data.input.percent);
                    if (!initialized)
                        shb_app_diagnostics.configuration_invalid = 1;
                }
                if (initialized && gateway.ready) {
                    for (uint8_t i = 0; i < 2; ++i)
                        if (e.data.input.toggles & (1u << i))
                            (void)shb_gateway_toggle(&gateway, i);
                    if (e.data.input.pot_changed)
                        (void)shb_gateway_pot(&gateway, e.data.input.percent,
                                              (ShbBand)e.data.input.band);
                }
            } else if (e.kind == EV_COMMAND && initialized && gateway.ready) {
                if (e.data.command.object == SHB_CMD_ONOFF)
                    (void)shb_gateway_onoff(&gateway, e.data.command.slave,
                                            e.data.command.value != 0);
                else
                    (void)shb_gateway_brightness(&gateway, e.data.command.slave,
                                                 e.data.command.value);
            } else if (e.kind == EV_READ && initialized && gateway.ready) {
                uint8_t i = e.data.command.slave;
                if (i < 2 && query_inflight[i]) {
                    query_objects[i] |= (uint8_t)(1u << e.data.command.object);
                } else if (i < 2 && !(dirty_responses & (1u << i))) {
                    Event q = {.kind = EV_QUERY};
                    if (shb_gateway_target(&gateway, i, &q.data.query.target)) {
                        q.data.query.query = e.data.command.query;
                        if (to_dali(&q)) {
                            query_inflight[i] = true;
                            query_id[i] = e.data.command.query;
                            query_objects[i] = (uint8_t)(1u << e.data.command.object);
                        } else
                            shb_app_diagnostics.result_event_loss = 1;
                    }
                } else
                    ++shb_app_diagnostics.query_rejected;
            } else if (e.kind == EV_RESULT && initialized && !e.data.result.initialization) {
                uint8_t i = e.data.result.slave;
                if (i < 2 && e.data.result.reason != SHB_DALI_SUPERSEDED) {
                    bool ov = (e.data.result.flags & 1) != 0, on = (e.data.result.flags & 2) != 0;
                    bool lv = (e.data.result.flags & 4) != 0;
                    if (e.data.result.query && query_inflight[i] &&
                        query_id[i] == e.data.result.query) {
                        if (e.data.result.revision == gateway.slave[i].revision) {
                            ShbSlaveState *state = &gateway.slave[i];
                            state->on_valid = ov;
                            state->level_valid = lv;
                            if (ov)
                                state->observed_on = on;
                            if (lv)
                                state->observed_level = e.data.result.level;
                            state->observed_at_ms = e.data.result.now;
                            state->observed_revision = e.data.result.revision;
                            /* A read never sets the actuation VERIFIED. */
                        }
                        mark_feedback(i, true, query_id[i], query_objects[i], e.data.result.reason,
                                      ov, on, lv, e.data.result.level);
                        query_inflight[i] = false;
                    } else if (!e.data.result.query) {
                        ShbActuation a = {i, shb_board_slaves[i].short_address,
                                          gateway.slave[i].target_level, e.data.result.revision,
                                          e.data.result.operation};
                        if (shb_gateway_result(&gateway, &a, ov, on, lv, e.data.result.level,
                                               e.data.result.now)) {
                            if (e.data.result.reason != SHB_DALI_SUCCESS)
                                gateway.slave[i].operation = SHB_FAILED;
                            mark_feedback(i, false, 0, SHB_STATE_ONOFF, e.data.result.reason, ov,
                                          on, lv, e.data.result.level);
                        }
                    }
                }
            }
        }
        /* No cross-task manager reads: initialization state is a byte snapshot. */
        gateway.ready = initialized && shb_app_diagnostics.init_done_mask == 3 &&
                        !shb_app_diagnostics.input_event_loss &&
                        !shb_app_diagnostics.result_event_loss;
        shb_app_diagnostics.ready = gateway.ready;
        for (uint8_t i = 0; i < 2; ++i) {
            if (gateway.ready && gateway.slave[i].operation == SHB_PENDING &&
                gateway.slave[i].revision != submitted[i]) {
                Event action = {.kind = EV_ACTION};
                if (shb_gateway_target(&gateway, i, &action.data.action) && to_dali(&action))
                    submitted[i] = action.data.action.revision;
            }
            if ((dirty_responses & (1u << i)) &&
                xQueueSend(qKNXEvents, &responses[i], 0) == pdPASS) {
                dirty_responses &= (uint8_t)~(1u << i);
                high_water(2, qKNXEvents);
            }
            if ((dirty & (1u << i)) && uxQueueMessagesWaiting(qKNXEvents) < 8 &&
                xQueueSend(qKNXEvents, &feedback[i], 0) == pdPASS) {
                dirty &= (uint8_t)~(1u << i);
                high_water(2, qKNXEvents);
            }
        }
        shb_app_diagnostics.stack_free_words[1] = uxTaskGetStackHighWaterMark(NULL);
    }
}
static void receive_host(void *context, const ShbKvtFrame *f) {
    (void)context;
    if (f->type == 3 && shb_host_accepts(&host_session, shb_app_diagnostics.ready != 0)) {
        (void)shb_knx_tx_confirm(&host_tx, f);
        return;
    }
    ShbKnxEvent command;
    if (shb_host_command(&host_session, shb_app_diagnostics.ready != 0, &shb_board_mapping, f,
                         &command) != SHB_INGRESS_OK) {
        ++shb_app_diagnostics.host_frames_rejected;
        return;
    }
    Event e = {.kind = command.read ? EV_READ : EV_COMMAND, .producer = 1};
    static uint32_t next_query;
    e.data.command.slave = command.slave_id;
    e.data.command.object = command.object;
    e.data.command.value = command.value;
    if (command.read) {
        if (++next_query == 0)
            ++next_query;
        e.data.command.query = next_query;
    }
    if (!to_gateway(&e))
        ++shb_app_diagnostics.host_frames_rejected;
}
static void knx_task(void *unused) {
    (void)unused;
    Event e;
    ShbFeedback batch = {0};
    unsigned index = 0;
    TickType_t last_service = xTaskGetTickCount();
    for (;;) {
        TickType_t now = xTaskGetTickCount();
        unsigned n = 0;
        uint8_t input[64];
        if (now - last_service >= pdMS_TO_TICKS(20)) {
            shb_board_uart_lost();
        }
        last_service = now;
        if (!shb_board_uart_read(input, sizeof(input), &n)) {
            ++shb_app_diagnostics.uart_discontinuities;
            shb_kvt_reset(&host_parser);
            shb_host_fault(&host_session);
            shb_knx_tx_fault(&host_tx);
        } else
            shb_kvt_feed(&host_parser, input, n, now, receive_host, NULL);
        shb_kvt_poll(&host_parser, now, receive_host, NULL);
        if (shb_knx_tx_poll(&host_tx, now) == SHB_TX_TIMEOUT)
            shb_host_fault(&host_session);
        /* STATUS wire is intentionally absent. Host session stays OFFLINE until
         * the approved future contract supplies a correlated READY exchange. */
        if (!shb_host_accepts(&host_session, shb_app_diagnostics.ready != 0)) {
            batch.count = 0;
            while (xQueueReceive(qKNXEvents, &e, 0) == pdPASS) {
            }
        } else {
            if (index >= batch.count && xQueueReceive(qKNXEvents, &e, 0) == pdPASS) {
                ShbSlaveState state = {0};
                uint8_t flags = e.data.feedback.flags;
                state.on_valid = (flags & 1) != 0;
                state.observed_on = (flags & 2) != 0;
                state.level_valid = (flags & 4) != 0;
                state.observed_level = e.data.feedback.level;
                batch.count = 0;
                (void)shb_feedback_build_mask(
                    &shb_board_mapping, &shb_board_slaves[e.data.feedback.slave], &state,
                    e.data.feedback.slave, e.data.feedback.reason != SHB_DALI_SUCCESS,
                    e.data.feedback.query != 0 ? e.data.feedback.object : 0, &batch);
                index = 0;
            }
            if (index < batch.count && host_tx.state == SHB_TX_IDLE) {
                ShbKvtFrame frame;
                uint8_t wire[41];
                if (shb_knx_tx_begin(&host_tx, &batch.group[index], batch.scaling[index], now,
                                     &frame)) {
                    n = (unsigned)shb_kvt_encode(&frame, wire);
                    if (!shb_board_uart_write(wire, n)) {
                        shb_knx_tx_fault(&host_tx);
                        shb_host_fault(&host_session);
                    }
                    ++index;
                }
            }
        }
        shb_app_diagnostics.stack_free_words[3] = uxTaskGetStackHighWaterMark(NULL);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack, uint32_t *size) {
    *tcb = &idle_control;
    *stack = idle_stack;
    *size = 128;
}
void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
    (void)task;
    (void)name;
    shb_board_panic(2);
}
void shb_tasks_start(void) {
    qGatewayEvents = xQueueCreateStatic(24, sizeof(Event), gateway_storage, &queue_control[0]);
    qDaliEvents = xQueueCreateStatic(16, sizeof(Event), dali_storage, &queue_control[1]);
    qKNXEvents = xQueueCreateStatic(16, sizeof(Event), knx_storage, &queue_control[2]);
    configASSERT(qGatewayEvents && qDaliEvents && qKNXEvents);
    configASSERT(xTaskCreateStatic(dali_task, "DALI", 384, NULL, 3, stacks_dali, &task_control[0]));
    configASSERT(
        xTaskCreateStatic(gateway_task, "Gateway", 256, NULL, 3, stacks_gateway, &task_control[1]));
    configASSERT(
        xTaskCreateStatic(inputs_task, "Inputs", 192, NULL, 2, stacks_inputs, &task_control[2]));
    configASSERT(xTaskCreateStatic(knx_task, "KNX", 384, NULL, 1, stacks_knx, &task_control[3]));
    vTaskStartScheduler();
    shb_board_panic(3);
}
