#include <M5GFX.h>

extern "C" void app_main(void)
{
  static lgfx::Light_PWM light;
  (void)light.init(128);
}
