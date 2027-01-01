#include <M5GFX.h>

lgfx::Light_PWM light;

void setup() {
  lgfx::Light_PWM::config_t cfg;
  cfg.pin_bl = 2;
  cfg.pwm_channel = 0;
  light.config(cfg);
  light.init(128);
  light.setBrightness(64);
}

void loop() {}
