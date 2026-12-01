#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include "esp_heap_caps.h"
#include "esp_psram.h"

void app_main(void)
{
    const size_t physical = esp_psram_get_size();
    const size_t size = 7 * 1024 * 1024;
    volatile uint32_t *buffer = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (physical != 8 * 1024 * 1024 || buffer == NULL) {
        printf("C61_PSRAM_FAIL physical=%zu largest=%zu\n",
               physical, heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
        return;
    }
    const size_t words = size / sizeof(uint32_t);
    for (size_t i = 0; i < words; ++i) buffer[i] = 0x12345678u ^ ((uint32_t)i * 2654435761u);
    for (size_t i = 0; i < words; ++i) {
        if (buffer[i] != (0x12345678u ^ ((uint32_t)i * 2654435761u))) {
            printf("C61_PSRAM_FAIL offset=%zu read=%" PRIx32 "\n", i, buffer[i]);
            return;
        }
    }
    printf("C61_PSRAM_PASS physical=%zu verified=%zu\n", physical, size);
}
