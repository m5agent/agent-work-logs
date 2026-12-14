#include <M5GFX.h>
#ifndef VSPI_HOST
#error "VSPI_HOST not defined with normal SDK headers"
#endif
static_assert(lgfx::Bus_SPI::config_t{}.spi_host == SPI3_HOST, "config_t::spi_host must be SPI3_HOST");
void setup() {}
void loop() {}
