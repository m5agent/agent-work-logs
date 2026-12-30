#pragma once
#include "FreeRTOS.h"
extern int g_sem_take_fail;
inline SemaphoreHandle_t xSemaphoreCreateMutex() { static int x; return &x; }
inline int xSemaphoreTake(SemaphoreHandle_t, int) { return g_sem_take_fail ? 0 : pdTRUE; }
inline void xSemaphoreGive(SemaphoreHandle_t) {}
inline TaskHandle_t xTaskGetCurrentTaskHandle() { return (TaskHandle_t)0x1234; }
inline TaskHandle_t xSemaphoreGetMutexHolder(SemaphoreHandle_t s) { return (TaskHandle_t)s; }

inline void vSemaphoreDelete(SemaphoreHandle_t) {}
