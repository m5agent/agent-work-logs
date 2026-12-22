#include <M5GFX.h>
#include <driver/gpio.h>

M5GFX display;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("M5DIAL_M5GFX_PROBE_START");
  bool ok = display.init();
  Serial.printf("display.init=%d board=%d\n", ok, (int)display.getBoard());
  display.setBrightness(128);
  gpio_drive_cap_t cap = GPIO_DRIVE_CAP_MAX;
  esp_err_t err = gpio_get_drive_capability(GPIO_NUM_9, &cap);
  Serial.printf("drive_cap_err=%d drive_cap=%d (expected 1)\n", (int)err, (int)cap);
  display.fillScreen(0x001F);
  display.setTextColor(0xFFFF, 0x001F);
  display.setTextDatum(middle_center);
  display.drawString("M5GFX #474 DIAL", display.width() / 2, display.height() / 2);
  Serial.println("M5DIAL_M5GFX_PROBE_READY");
}

void loop() {
  delay(1000);
}
