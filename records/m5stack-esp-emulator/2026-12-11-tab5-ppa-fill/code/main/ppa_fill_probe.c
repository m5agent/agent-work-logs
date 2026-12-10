#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/ppa.h"
#include "esp_cache.h"
#include "esp_heap_caps.h"

enum { WIDTH = 64, HEIGHT = 4, MAX_BYTES = WIDTH * HEIGHT * 4 };
static uint8_t *buffer;
static ppa_client_handle_t client;

static void check_fill(const char *name, ppa_fill_color_mode_t mode, uint32_t color,
                       const uint8_t *expected, size_t pattern_size, size_t bytes_per_pixel)
{
    memset(buffer, 0xd7, MAX_BYTES);
    ESP_ERROR_CHECK(esp_cache_msync(buffer, MAX_BYTES, ESP_CACHE_MSYNC_FLAG_DIR_C2M));
    ppa_fill_oper_config_t config = {
        .out = {.buffer = buffer, .buffer_size = MAX_BYTES, .pic_w = WIDTH,
                .pic_h = HEIGHT, .fill_cm = mode},
        .fill_block_w = WIDTH, .fill_block_h = HEIGHT, .fill_argb_color.val = color,
        .mode = PPA_TRANS_MODE_BLOCKING,
    };
    if (mode == PPA_FILL_COLOR_MODE_GRAY8) {
        config.fill_gray8_color.gray = (uint8_t)color;
    } else if (mode == PPA_FILL_COLOR_MODE_YUV422_UYVY) {
        config.fill_yuv_color = (color_macroblock_yuv_data_t){
            .y = (uint8_t)color, .u = (uint8_t)(color >> 8), .v = (uint8_t)(color >> 16),
        };
    }
    ESP_ERROR_CHECK(ppa_do_fill(client, &config));
    const size_t written = WIDTH * HEIGHT * bytes_per_pixel;
    for (size_t i = 0; i < written; i++) {
        if (buffer[i] != expected[i % pattern_size]) {
            printf("PPA_PROBE_FAIL %s index=%zu got=%02x expected=%02x\n",
                   name, i, buffer[i], expected[i % pattern_size]);
            abort();
        }
    }
    for (size_t i = written; i < MAX_BYTES; i++) {
        assert(buffer[i] == 0xd7);
    }
    printf("PPA_PROBE_OK %s bytes=%zu pattern=", name, written);
    for (size_t i = 0; i < pattern_size; i++) {
        printf("%02x", buffer[i]);
    }
    puts("");
}

void app_main(void)
{
    buffer = heap_caps_aligned_alloc(64, MAX_BYTES, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    assert(buffer != NULL);
    const ppa_client_config_t client_config = {.oper_type = PPA_OPERATION_FILL};
    ESP_ERROR_CHECK(ppa_register_client(&client_config, &client));
    check_fill("m5tabos-rgb565", PPA_FILL_COLOR_MODE_RGB565, 0xff080c18,
               (uint8_t[]){0x63, 0x08}, 2, 2);
    check_fill("amber-rgb565", PPA_FILL_COLOR_MODE_RGB565, 0xffffd000,
               (uint8_t[]){0x80, 0xfe}, 2, 2);
    check_fill("argb8888", PPA_FILL_COLOR_MODE_ARGB8888, 0x80112233,
               (uint8_t[]){0x33, 0x22, 0x11, 0x80}, 4, 4);
    check_fill("rgb888", PPA_FILL_COLOR_MODE_RGB888, 0x80112233,
               (uint8_t[]){0x33, 0x22, 0x11}, 3, 3);
    ESP_ERROR_CHECK(ppa_set_rgb2gray_formula(85, 86, 85));
    check_fill("gray-85-86-85", PPA_FILL_COLOR_MODE_GRAY8, 0xa1, (uint8_t[]){0xa1}, 1, 1);
    ESP_ERROR_CHECK(ppa_set_rgb2gray_formula(100, 56, 100));
    check_fill("gray-100-56-100", PPA_FILL_COLOR_MODE_GRAY8, 0xa1, (uint8_t[]){0xa1}, 1, 1);
    // color_macroblock_yuv_data_t holds Y, U, V; the LL builds the UYVY word.
    check_fill("uyvy422", PPA_FILL_COLOR_MODE_YUV422_UYVY, 0x00aa55ff,
               (uint8_t[]){0x55, 0xff, 0xaa, 0xff}, 4, 2);
    ESP_ERROR_CHECK(ppa_unregister_client(client));
    free(buffer);
    puts("PPA_PROBE_PASS");
}
