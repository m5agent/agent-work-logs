#include <M5GFX.h>
#include <lgfx/v1/platforms/esp32/Bus_SPI.hpp>
#include <cstdio>

#if defined(CONFIG_IDF_TARGET_ESP32P4) || defined(CONFIG_IDF_TARGET_ESP32S31)
#ifndef LGFX_SPI_DMA_DESC_ALIGN8
#error "LGFX_SPI_DMA_DESC_ALIGN8 must be defined on AXI-DMA SPI targets"
#endif
static_assert(alignof(dma_descriptor_align8_t) == 8, "AXI DMA descriptor must be 8-byte aligned");
static_assert(sizeof(dma_descriptor_align8_t) == 16, "AXI DMA descriptor must be 16 bytes");
#else
static_assert(alignof(dma_descriptor_t) == 4, "AHB DMA descriptor must be 4-byte aligned");
#endif

extern "C" void app_main(void)
{
  printf("TARGET_CHECK OK\n");
}
