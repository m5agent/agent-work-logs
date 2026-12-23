#include <M5Unified.h>
#include <driver/gpio.h>

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("M5DIAL_M5UNIFIED_PROBE_START");
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.printf("m5.begin=1 board=%d\n", (int)M5.Display.getBoard());
  M5.Display.setBrightness(128);
  gpio_drive_cap_t cap = GPIO_DRIVE_CAP_MAX;
  esp_err_t err = gpio_get_drive_capability(GPIO_NUM_9, &cap);
  Serial.printf("drive_cap_err=%d drive_cap=%d (expected 1)\n", (int)err, (int)cap);
  M5.Display.fillScreen(0x001F);
  M5.Display.setTextColor(0xFFFF, 0x001F);
  M5.Display.setTextDatum(middle_center);
  M5.Display.drawString("M5UNIFIED 0.3.2", M5.Display.width() / 2, M5.Display.height() / 2);
  Serial.println("M5DIAL_M5UNIFIED_PROBE_READY");
}

void loop() {
  delay(1000);
}
