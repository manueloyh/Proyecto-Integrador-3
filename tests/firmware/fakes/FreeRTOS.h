#ifndef TEST_FREERTOS_H
#define TEST_FREERTOS_H
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
typedef uint32_t StackType_t;
typedef struct { unsigned unused; } StaticTask_t;
typedef unsigned UBaseType_t;
typedef int BaseType_t;
typedef uint32_t TickType_t;
#define pdPASS 1
#define pdFAIL 0
#define configASSERT(x) do { if(!(x)) abort(); } while(0)
void fake_enter(void);
void fake_exit(void);
#define taskENTER_CRITICAL() fake_enter()
#define taskEXIT_CRITICAL() fake_exit()
#endif
