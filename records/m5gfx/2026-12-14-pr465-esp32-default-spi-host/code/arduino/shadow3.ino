#include <driver/spi_master.h>
#ifndef VSPI_HOST
#error "VSPI_HOST missing before undef"
#endif
#undef VSPI_HOST
#include <M5GFX.h>
static_assert(lgfx::Bus_SPI::config_t{}.spi_host == SPI3_HOST, "head must select SPI3 when VSPI_HOST is undefined");
void setup() {}
void loop() {}
