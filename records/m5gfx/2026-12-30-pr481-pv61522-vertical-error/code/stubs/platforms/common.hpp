#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
extern uint32_t g_millis;
extern int g_fail_psram_alloc_after;
extern int g_psram_alloc_count;
extern int g_psram_live;
extern size_t g_psram_last_sizes[16];
extern int g_psram_size_count;

static inline uint32_t millis() { g_millis += 1000; return g_millis; }
static inline void delay(uint32_t) {}
static inline void task_delay(uint32_t) {}
enum pin_mode_t { input, output };
static inline void gpio_hi(int) {}
static inline void gpio_lo(int) {}
static inline int gpio_in(int) { return 1; }
static inline void pinMode(int, pin_mode_t) {}
static inline void rst_control(bool) {}
static inline void* heap_alloc_psram(size_t n) {
  if (g_fail_psram_alloc_after >= 0 && g_psram_alloc_count++ >= g_fail_psram_alloc_after) return nullptr;
  void* p = malloc(n);
  if (p) {
    if (g_psram_size_count < 16) g_psram_last_sizes[g_psram_size_count++] = n;
    ++g_psram_live;
  }
  return p;
}
static inline void* heap_alloc_dma(size_t n) { return malloc(n); }
static inline void heap_free(void* p) { if (p) --g_psram_live; free(p); }
