#include <M5Unified.h>

// M5Unified #473 probe: address-only I2C transactions to internal RTC/touch
// while the M5Dial backlight is driven by PWM.
struct Phase {
  const char* name;
  uint8_t brightness;
  uint32_t freq;
  uint32_t duration_ms;
};

static Phase phases[] = {
  {"br128_400k", 128, 400000, 4000},
  {"br0_400k",     0, 400000, 2000},
  {"br255_400k", 255, 400000, 2000},
  {"br128_100k", 128, 100000, 2000},
};

static const uint8_t addrs[] = { 0x51, 0x38 };

void setup() {
  Serial.begin(115200);
  auto cfg = M5.config();
  cfg.internal_rtc = false;
  M5.begin(cfg);
  M5.In_I2C.begin();
  delay(300);
  Serial.printf("PROBE_START board=%d w=%d h=%d in_i2c=%d\n",
                (int)M5.getBoard(), (int)M5.Display.width(),
                (int)M5.Display.height(), (int)M5.In_I2C.isEnabled());
  Serial.flush();

  for (auto& p : phases) {
    M5.Display.setBrightness(p.brightness);
    uint32_t fails = 0, total = 0;
    uint32_t start_ms = millis();
    while (millis() - start_ms < p.duration_ms) {
      for (auto a : addrs) {
        const bool ok = M5.In_I2C.start(a, false, p.freq);
        if (!M5.In_I2C.stop() || !ok) {
          ++fails;
        }
        ++total;
      }
    }
    Serial.printf("PHASE %s addr=0x51+0x38 fail=%lu total=%lu\n",
                  p.name, (unsigned long)fails, (unsigned long)total);
    Serial.flush();
  }
  Serial.println("PROBE_DONE");
  Serial.flush();
}

void loop() {
  delay(1000);
  Serial.println("ALIVE");
  Serial.flush();
}
