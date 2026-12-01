// m5stack/M5Unified PR #454 @ ff36680 - control: plain public Speaker tone vs Buzzer tone.
// Same virtual device and M5.begin() config as the Timing probe.
#include <M5Unified.h>

static uint32_t wait_public(uint32_t timeout_ms)
{
  const uint32_t t0 = millis();
  while (M5.Speaker.getPlayingChannels() && (millis() - t0) < timeout_ms) { M5.update(); delay(1); }
  return millis() - t0;
}

static uint32_t wait_buzzer(uint32_t timeout_ms)
{
  const uint32_t t0 = millis();
  while (M5.Buzzer.isPlaying() && (millis() - t0) < timeout_ms) { M5.update(); delay(1); }
  return millis() - t0;
}

void setup()
{
  Serial.begin(115200);
  delay(300);
  auto cfg = M5.config();
  cfg.internal_spk = true;
  cfg.internal_mic = false;
  cfg.serial_baudrate = 0;
  M5.begin(cfg);
  delay(300);

  Serial.printf("BUZZER6 board=%d enabled=%d t=%u\n", (int)M5.getBoard(), M5.Buzzer.isEnabled() ? 1 : 0, (unsigned)millis());

  // Public channel, cold.
  const bool p1s = M5.Speaker.tone(1000.0f, 150);
  const uint32_t p1 = wait_public(8000);
  Serial.printf("BUZZER6 public_cold started=%d idle_after_ms=%u t=%u\n", p1s ? 1 : 0, (unsigned)p1, (unsigned)millis());

  delay(400);

  // Public channel, warm.
  const bool p2s = M5.Speaker.tone(1000.0f, 150);
  const uint32_t p2 = wait_public(8000);
  Serial.printf("BUZZER6 public_warm started=%d idle_after_ms=%u t=%u\n", p2s ? 1 : 0, (unsigned)p2, (unsigned)millis());

  delay(400);

  // Buzzer, warm Speaker.
  const bool b1s = M5.Buzzer.tone(1000.0f, 150);
  const uint32_t b1 = wait_buzzer(8000);
  Serial.printf("BUZZER6 buzzer_warm started=%d idle_after_ms=%u t=%u\n", b1s ? 1 : 0, (unsigned)b1, (unsigned)millis());

  delay(400);

  // Public again.
  const bool p3s = M5.Speaker.tone(1000.0f, 150);
  const uint32_t p3 = wait_public(8000);
  Serial.printf("BUZZER6 public_again started=%d idle_after_ms=%u t=%u\n", p3s ? 1 : 0, (unsigned)p3, (unsigned)millis());

  Serial.printf("BUZZER6 RESULT\n");
  Serial.flush();
}

void loop()
{
  M5.update();
  M5.delay(10);
}
