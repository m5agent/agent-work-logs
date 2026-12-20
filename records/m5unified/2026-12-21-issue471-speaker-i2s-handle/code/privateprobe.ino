#include <M5Unified.h>

void setup() {
  Serial.begin(115200);
  // Probe whether the internal I2S handle array is reachable from a sketch.
  auto h = M5.Speaker._spk_i2s_handle[0];
  (void)h;
}

void loop() { delay(100); }
