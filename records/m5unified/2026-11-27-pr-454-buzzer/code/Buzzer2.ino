// Focused timing follow-up for m5stack/M5Unified PR #454, Cardputer-ADV virtual device.
#include <M5Unified.h>

static int g_fail = 0;
static void check(bool ok, const char* name)
{
  Serial.printf("BUZZER2 %s %s\n", name, ok ? "PASS" : "FAIL");
  if (!ok) { ++g_fail; }
}

static uint32_t wait_until_idle(uint32_t timeout_ms)
{
  const uint32_t t0 = M5.millis();
  while (M5.Buzzer.isPlaying() && (M5.millis() - t0) < timeout_ms) { M5.update(); delay(1); }
  return M5.millis() - t0;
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
  Serial.printf("BUZZER2 board=%d enabled=%d\n", (int)M5.getBoard(), M5.Buzzer.isEnabled());

  // Fresh finite tone, no queued predecessor.
  check(M5.Buzzer.tone(1000.0f, 150), "finite150_start");
  delay(20);
  const bool playing20 = M5.Buzzer.isPlaying();
  const uint32_t finite_ms = wait_until_idle(5000);
  Serial.printf("BUZZER2 finite150_playing_at20ms=%d idle_after_ms=%u\n", playing20 ? 1 : 0, (unsigned)finite_ms);
  check(finite_ms >= 100, "finite150_idle_reached");

  delay(500);

  // Continuous tone then stop(), measured to idle with a wide bound.
  check(M5.Buzzer.tone(2000.0f), "continuous_start");
  delay(100);
  check(M5.Buzzer.isPlaying(), "continuous_playing_100ms");
  M5.Buzzer.stop();
  const uint32_t stop_ms = wait_until_idle(5000);
  Serial.printf("BUZZER2 stop_idle_after_ms=%u\n", (unsigned)stop_ms);
  check(stop_ms < 5000, "stop_reaches_idle");

  // 2 kHz continuous playback window for PCM capture.
  Serial.printf("BUZZER2 AUDIO_BEGIN\n");
  Serial.flush();
  check(M5.Buzzer.tone(2000.0f), "audio_start");
  for (int i = 0; i < 400; ++i) { M5.update(); delay(10); }
  M5.Buzzer.stop();
  delay(50);
  Serial.printf("BUZZER2 AUDIO_DONE\n");
  Serial.flush();

  Serial.printf("BUZZER2 RESULT fail=%d\n", g_fail);
  Serial.flush();
}

void loop()
{
  M5.update();
  M5.delay(10);
}
