#include "M5GFX.h"
static_assert(lgfx::v1::Bus_SPI::config_t{}.spi_host == EXPECT_NORMAL,
              "unexpected default host with normal IDF 6 headers");
int host_normal() { return (int)lgfx::v1::Bus_SPI::config_t{}.spi_host; }
