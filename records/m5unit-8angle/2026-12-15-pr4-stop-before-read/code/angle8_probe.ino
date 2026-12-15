#include <Wire.h>
#include "M5_ANGLE8.h"

M5_ANGLE8 angle8;

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("PROBE_BEGIN");
  bool ok = angle8.begin(0x43, 2, 1);
  Serial.printf("PROBE_BEGIN_RET=%d\n", ok ? 1 : 0);
  uint8_t ver = angle8.getVersion();
  Serial.printf("PROBE_VERSION=0x%02X\n", ver);
  uint8_t dig = angle8.getDigitalInput();
  Serial.printf("PROBE_DIGITAL=0x%02X\n", dig);
  for (uint8_t ch = 0; ch < 8; ch++) {
    uint16_t v12 = angle8.getAnalogInput(ch, _12bit);
    Serial.printf("PROBE_ADC12_%u=%u\n", ch, v12);
  }
  uint16_t v8 = angle8.getAnalogInput(0, _8bit);
  Serial.printf("PROBE_ADC8_0=%u\n", v8);
  bool led_ok = angle8.setLEDColor(0, 0x112233, 50);
  Serial.printf("PROBE_LED_RET=%d\n", led_ok ? 1 : 0);
  Serial.println("PROBE_DONE");
}

void loop() { delay(1000); }
