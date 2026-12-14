#include <cstdio>
#include "M5GFX.h"
#include "soc/gpio_reg.h"
extern int host_normal();
extern int host_shadow();
extern "C" void app_main(void)
{
    std::printf("M5GFX465 host_normal=%d host_shadow=%d\n", host_normal(), host_shadow());
    lgfx::v1::Bus_SPI bus;
    auto cfg = bus.config();
    cfg.pin_sclk = 14;
    cfg.pin_mosi = 13;
    cfg.pin_miso = 12;
    cfg.freq_write = 1000000;
    cfg.freq_read = 1000000;
    bus.config(cfg);
    bool ok = bus.init();
    std::printf("M5GFX465 bus_host=%d init=%d sclk14=%u mosi13=%u miso12=%u\n",
        (int)bus.config().spi_host, (int)ok,
        (unsigned)REG_READ(GPIO_FUNC14_OUT_SEL_CFG_REG),
        (unsigned)REG_READ(GPIO_FUNC13_OUT_SEL_CFG_REG),
        (unsigned)REG_READ(GPIO_FUNC12_OUT_SEL_CFG_REG));
    std::printf("M5GFX465 done\n");
}
