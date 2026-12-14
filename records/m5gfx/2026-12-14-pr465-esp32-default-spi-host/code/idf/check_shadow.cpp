#include <driver/spi_master.h>
#undef VSPI_HOST
#include "M5GFX.h"
static_assert(lgfx::v1::Bus_SPI::config_t{}.spi_host == EXPECT_SHADOW,
              "unexpected default host when VSPI_HOST is undefined");
int host_shadow() { return (int)lgfx::v1::Bus_SPI::config_t{}.spi_host; }
