#include <M5Unified.h>

void setup() {
  Serial.begin(115200);
  delay(50);
  Serial.printf("RESET_REASON=%d\n", (int)esp_reset_reason());
  uint32_t t0 = millis();
  M5.begin(M5.config());
  Serial.printf("M5_BEGIN_MS=%lu\n", (unsigned long)(millis() - t0));
  Serial.printf("BOARD=%d DISPLAY_BOARD=%d\n", (int)M5.getBoard(), (int)M5.Display.getBoard());
  Serial.printf("PANEL_NULL=%d W=%d H=%d\n", M5.Display.getPanel() == nullptr,
                (int)M5.Display.width(), (int)M5.Display.height());
  M5.Display.setTextDatum(middle_center);
  M5.Display.drawString("hello", M5.Display.width() / 2, M5.Display.height() / 2);
  Serial.println("DRAWN");
}

void loop() { delay(100); }
