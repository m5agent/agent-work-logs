#pragma once
#include "FreeRTOS.h"
#ifdef __cplusplus
extern "C" {
#endif
void vTaskDelay(uint32_t ticks);
BaseType_t xTaskCreate(void (*fn)(void*), const char* name, uint32_t stack, void* param, int prio, TaskHandle_t* handle);
void vTaskDelete(void* handle);
#ifdef __cplusplus
}
#endif
