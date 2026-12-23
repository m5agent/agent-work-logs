#pragma once
#include <stdlib.h>
#define MALLOC_CAP_SPIRAM 0
#define MALLOC_CAP_8BIT 0
extern int g_alloc_calls, g_free_calls, g_live_blocks, g_fail_at;
static inline void* heap_caps_malloc(size_t n, int caps){
    (void)caps;
    int idx = g_alloc_calls++;
    if (idx == g_fail_at) return NULL;
    void* p = malloc(n);
    if (p) g_live_blocks++;
    return p;
}
static inline void heap_caps_free(void* p){
    if (!p) return;
    g_free_calls++;
    g_live_blocks--;
    free(p);
}
