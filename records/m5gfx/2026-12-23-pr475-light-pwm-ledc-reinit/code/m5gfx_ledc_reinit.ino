#include <M5GFX.h>
#include <driver/gpio.h>
#include <soc/gpio_struct.h>
#include <esp32-hal-ledc.h>
#include <esp32-hal-periman.h>

M5GFX display;
static constexpr uint8_t BL_PIN = 9;

static void report(const char* tag, bool ok)
{
  delay(20);
  uint32_t freq = ledcReadFreq(BL_PIN);
  uint32_t duty = ledcRead(BL_PIN);
  uint32_t func_sel = GPIO.func_out_sel_cfg[BL_PIN].func_sel;
  int bus = (int)perimanGetPinBusType(BL_PIN);
  Serial.printf("%s ok=%d freq=%lu duty=%lu func_sel=%lu bus=%d\n",
                tag, (int)ok, (unsigned long)freq, (unsigned long)duty,
                (unsigned long)func_sel, bus);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("M5GFX_PR475_PROBE_START");

  // Initial panel/light bring-up through M5GFX (first Light_PWM::init on pin 9).
  bool ok = display.init();
  Serial.printf("display.init=%d board=%d\n", (int)ok, (int)display.getBoard());
  report("after_display_init", ok);
  display.setBrightness(128);
  display.fillScreen(0x001F);
  display.setTextColor(0xFFFF, 0x001F);
  display.setTextDatum(middle_center);
  display.drawString("M5GFX #475 REINIT", display.width() / 2, display.height() / 2);
  delay(200);
  Serial.println("M5GFX_PR475_DRAW_DONE");

  // Re-initialize Light_PWM on the same pin with different frequencies.
  lgfx::Light_PWM light;
  lgfx::Light_PWM::config_t cfg;
  cfg.pin_bl = BL_PIN;
  cfg.freq = 44100;
  cfg.pwm_channel = 7;
  cfg.invert = false;
  light.config(cfg);

  bool r1 = light.init(128);
  report("init_44100_b128", r1);

  cfg.freq = 20000; light.config(cfg);
  bool r2 = light.init(128);
  report("init_20000_b128", r2);

  cfg.freq = 1200; light.config(cfg);
  bool r3 = light.init(128);
  report("init_1200_b128", r3);

  cfg.freq = 44100; light.config(cfg);
  bool r4 = light.init(0);
  report("init_44100_b0", r4);

  cfg.freq = 44100; light.config(cfg);
  bool r5 = light.init(128);
  report("init_44100_restore", r5);

  Serial.println("M5GFX_PR475_PROBE_READY");
}

void loop() {
  delay(1000);
}
