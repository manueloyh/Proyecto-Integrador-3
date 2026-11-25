#ifndef TEST_TASK_H
#define TEST_TASK_H
#include "FreeRTOS.h"
typedef StaticTask_t *TaskHandle_t;
TaskHandle_t xTaskCreateStatic(void (*fn)(void *),const char *,uint32_t,void *,unsigned,StackType_t *,StaticTask_t *);
void vTaskStartScheduler(void);
void vTaskDelay(uint32_t);
TickType_t xTaskGetTickCount(void);
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t);
#endif
