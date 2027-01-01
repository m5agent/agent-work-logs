#pragma once
#include <cstdio>
extern int g_esp_logw_count;
#define ESP_LOGE(tag, fmt, ...) do { (void)(tag); } while (0)
#define ESP_LOGW(tag, fmt, ...) do { (void)(tag); ++g_esp_logw_count; } while (0)
