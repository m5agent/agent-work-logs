// M5GFX #462 repro: GT911 stale 0x814E after finger lift during a >=128 ms busy loop.
// Build: M5GFX 0.3.1 (master 504242a) + M5Unified 0.3.1, m5stack:esp32:m5stack_papers3
#include <M5Unified.h>

static uint32_t last_status_ms = 0;

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  delay(300);
  Serial.printf("REPRO_START board=%d ms=%u\n", (int)M5.getBoard(), (unsigned)millis());
  Serial.flush();
}

void loop() {
  M5.update();
  const auto& t = M5.Touch.getDetail();
  uint32_t ms = millis();

  if (t.wasPressed()) {
    Serial.printf("EV wasPressed x=%d y=%d ms=%u\n", t.x, t.y, (unsigned)ms);
    Serial.flush();
    // e-ink refresh / HTTPS fetch stand-in: finger is lifted inside this window
    delay(8000);
    Serial.printf("EV busy_end ms=%u\n", (unsigned)millis());
    Serial.flush();
    uint32_t until = millis() + 1200;
    while (millis() < until) {
      M5.update();
      const auto& d = M5.Touch.getDetail();
      Serial.printf("AFTER ms=%u count=%u pressed=%d holding=%d x=%d y=%d\n",
                    (unsigned)millis(), (unsigned)M5.Touch.getCount(),
                    (int)d.isPressed(), (int)d.isHolding(), d.x, d.y);
      Serial.flush();
      delay(50);
    }
  } else if (t.wasReleased()) {
    Serial.printf("EV wasReleased ms=%u\n", (unsigned)ms);
    Serial.flush();
  }

  if (ms - last_status_ms >= 100) {
    last_status_ms = ms;
    Serial.printf("ST ms=%u count=%u pressed=%d hold=%d x=%d y=%d\n",
                  (unsigned)ms, (unsigned)M5.Touch.getCount(), (int)t.isPressed(),
                  (int)t.isHolding(), t.x, t.y);
    Serial.flush();
  }
  delay(20);
}
