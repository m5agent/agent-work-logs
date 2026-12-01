// m5stack/M5Unified PR #454 @ ff36680 - isPlaying() latency, Cardputer-ADV virtual device.
#include <M5Unified.h>

static uint32_t wait_idle(uint32_t timeout_ms)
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

  Serial.printf("BUZZER3 board=%d enabled=%d\n", (int)M5.getBoard(), M5.Buzzer.isEnabled() ? 1 : 0);

  // 1st finite tone of the session (cold: Speaker/I2S lazy start).
  const uint32_t t0 = millis();
  const bool started = M5.Buzzer.tone(1000.0f, 150);
  const uint32_t cold_ms = wait_idle(5000);
  Serial.printf("BUZZER3 cold_tone started=%d idle_after_ms=%u\n", started ? 1 : 0, (unsigned)cold_ms);

  delay(500);

  // 2nd finite tone, Speaker already warm.
  const uint32_t t1 = millis();
  const bool started2 = M5.Buzzer.tone(1000.0f, 150);
  const uint32_t warm_ms = wait_idle(5000);
  Serial.printf("BUZZER3 warm_tone started=%d idle_after_ms=%u\n", started2 ? 1 : 0, (unsigned)warm_ms);

  delay(200);

  // 3rd finite tone for consistency.
  const bool started3 = M5.Buzzer.tone(1500.0f, 100);
  const uint32_t warm_ms2 = wait_idle(5000);
  Serial.printf("BUZZER3 warm_tone2 started=%d idle_after_ms=%u\n", started3 ? 1 : 0, (unsigned)warm_ms2);

  delay(200);

  // Continuous tone then stop(), measured to idle.
  const bool cont = M5.Buzzer.tone(2000.0f);
  delay(100);
  const bool playing = M5.Buzzer.isPlaying();
  const uint32_t ts = millis();
  M5.Buzzer.stop();
  const uint32_t stop_ms = wait_idle(5000);
  Serial.printf("BUZZER3 continuous started=%d playing_100ms=%d stop_idle_after_ms=%u\n",
                cont ? 1 : 0, playing ? 1 : 0, (unsigned)stop_ms);

  Serial.printf("BUZZER3 RESULT\n");
  Serial.flush();
  (void)t0; (void)t1; (void)ts;
}

void loop()
{
  M5.update();
  M5.delay(10);
}
