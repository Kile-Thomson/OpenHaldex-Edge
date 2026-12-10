#pragma once
// Off-target FreeRTOS shim — base types only.
#include <cstdint>

typedef int      BaseType_t;
typedef unsigned UBaseType_t;
typedef uint32_t TickType_t;

#ifndef pdTRUE
#define pdTRUE  1
#define pdFALSE 0
#define pdPASS  1
#define pdFAIL  0
#endif

#ifndef portMAX_DELAY
#define portMAX_DELAY 0xFFFFFFFF
#endif

// Queue handle type only — the UDS RX queue is declared in defs.h; the queue
// API itself lives in firmware TUs excluded from the native build.
typedef void *QueueHandle_t;

#ifndef portTICK_PERIOD_MS
#define portTICK_PERIOD_MS 1
#endif

// Spinlock critical sections (portmacro.h on target). Single-threaded on the
// host, so they do nothing.
typedef struct { uint32_t owner; uint32_t count; } portMUX_TYPE;
#ifndef portMUX_INITIALIZER_UNLOCKED
#define portMUX_INITIALIZER_UNLOCKED {0, 0}
#endif
#define portENTER_CRITICAL(mux) ((void)(mux))
#define portEXIT_CRITICAL(mux) ((void)(mux))
