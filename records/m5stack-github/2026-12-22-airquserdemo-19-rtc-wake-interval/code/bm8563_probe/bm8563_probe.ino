#include <Wire.h>
#include "I2C_BM8563.h"

I2C_BM8563 rtc(I2C_BM8563_DEFAULT_ADDRESS, Wire);

static void probe(int requested) {
  rtc.clearIRQ();
  int ret = rtc.SetAlarmIRQ(requested);
  uint8_t ctrl = rtc.ReadReg(0x0E);
  uint8_t timer = rtc.ReadReg(0x0F);
  Serial.printf("PROBE requested=%d ret=%d reg0E=0x%02X reg0F=%u\n", requested, ret, ctrl, (unsigned)timer);
  delay(20);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Wire.begin(21, 22);
  rtc.begin();
  Serial.println("BM8563_PROBE_START lib=I2C_BM8563_1.0.4");
  probe(30);
  probe(255);
  probe(256);
  probe(300);
  probe(330);
  probe(600);
  probe(15359);
  probe(15360);
  probe(15361);
  probe(86400);
  probe(900);
  Serial.println("BM8563_PROBE_DONE");
}

void loop() {}
