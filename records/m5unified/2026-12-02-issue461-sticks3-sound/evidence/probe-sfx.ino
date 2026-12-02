// StickS3 sound probe for M5Unified 0.3.0 vs 0.3.1
// Plays one 880 Hz tone, then a burst of short game-style SFX with the
// same call shape as the report: M5.Speaker.tone(freq, ms, -1, stopPrev).
#include <M5Unified.h>

static void spin(uint32_t ms)
{
  uint32_t t0 = millis();
  while (millis() - t0 < ms) { M5.update(); delay(5); }
}

void setup()
{
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  spin(1500);
  Serial.printf("PROBE_BOARD=%d\n", (int)M5.getBoard());
  Serial.printf("PROBE_SPK_EN=%d\n", M5.Speaker.isEnabled());
  Serial.printf("PROBE_SPK_RATE=%u\n", (unsigned)M5.Speaker.config().sample_rate);
  M5.Speaker.setVolume(255);

  Serial.println("PROBE_TONE_START");
  M5.Speaker.tone(880.0f, 1000, -1, true);
  spin(1300);
  Serial.printf("PROBE_TONE_DONE playing=%d\n", (int)M5.Speaker.isPlaying());
  spin(500);

  Serial.println("PROBE_SFX_START");
  for (int i = 0; i < 40; ++i) {
    M5.Speaker.tone(440.0f + (i % 8) * 110.0f, 60, -1, true);
    M5.update();
    delay(40);
  }
  Serial.println("PROBE_SFX_DONE");
  spin(500);
  M5.Speaker.stop();
  Serial.println("PROBE_DONE");
}

void loop()
{
  M5.update();
  delay(10);
}
