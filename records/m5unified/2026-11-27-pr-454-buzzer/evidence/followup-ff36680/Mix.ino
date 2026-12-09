// m5stack/M5Unified PR #454 @ ff36680 - channel isolation + PCM window, Cardputer-ADV.
#include <M5Unified.h>

static int g_fail = 0;
static void check(bool ok, const char* name)
{
  Serial.printf("BUZZER4 %s %s\n", name, ok ? "PASS" : "FAIL");
  if (!ok) { ++g_fail; }
}

static int16_t g_public[64];
static void make_public_tone(void)
{
  // 1378 Hz square at 44100 Hz: 16 low / 16 high, exactly 2 periods in 64 samples.
  for (int i = 0; i < 64; ++i) { g_public[i] = ((i / 16) & 1) ? 12000 : -12000; }
}

static void wait_idle(uint32_t timeout_ms)
{
  const uint32_t t0 = millis();
  while (M5.Buzzer.isPlaying() && (millis() - t0) < timeout_ms) { M5.update(); delay(1); }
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

  Serial.printf("BUZZER4 board=%d enabled=%d\n", (int)M5.getBoard(), M5.Buzzer.isEnabled() ? 1 : 0);
  check(M5.Buzzer.isEnabled(), "enabled");
  check(!M5.Buzzer.isPlaying(), "idle_at_start");
  check(!M5.Buzzer.tone(0.0f), "reject_freq_0");
  check(!M5.Buzzer.tone(1000.0f, 0), "reject_duration_0");
  check(!M5.Buzzer.isPlaying(), "idle_after_rejects");

  // Buzzer alone must not show up as a public channel.
  check(M5.Buzzer.tone(2000.0f), "continuous_start");
  delay(30);
  check(M5.Buzzer.isPlaying(), "continuous_playing");
  check(M5.Speaker.getPlayingChannels() == 0, "continuous_public_count_0");
  check(!M5.Speaker.isPlaying(), "continuous_public_isplaying_false");
  check(M5.Buzzer.tone(1000.0f, 150), "retrigger_finite");
  wait_idle(5000);
  check(!M5.Buzzer.isPlaying(), "finite_idle_reached");

  // Public channel alone, then mixed with the Buzzer, then public alone again.
  make_public_tone();
  check(M5.Speaker.playRaw(g_public, 64, 44100, false, ~0u, 0), "public_start");
  delay(30);
  check(M5.Speaker.getPlayingChannels() == 1, "public_count_1");

  Serial.printf("BUZZER4 PUB_BEGIN t=%u\n", (unsigned)millis());
  Serial.flush();
  for (int i = 0; i < 70; ++i) { M5.update(); delay(10); }

  Serial.printf("BUZZER4 MIX_BEGIN t=%u\n", (unsigned)millis());
  Serial.flush();
  check(M5.Buzzer.tone(2000.0f), "buzzer_with_public_start");
  for (int i = 0; i < 80; ++i) { M5.update(); delay(10); }
  check(M5.Speaker.getPlayingChannels() == 1, "public_count_1_with_buzzer");
  check(M5.Speaker.isPlaying(), "public_isplaying_with_buzzer");
  check(M5.Buzzer.isPlaying(), "buzzer_playing_with_public");

  M5.Buzzer.stop();
  Serial.printf("BUZZER4 MIX_END t=%u\n", (unsigned)millis());
  Serial.flush();
  for (int i = 0; i < 80; ++i) { M5.update(); delay(10); }
  delay(50);
  check(M5.Speaker.getPlayingChannels() == 1, "public_survives_buzzer_end");
  check(!M5.Buzzer.isPlaying(), "buzzer_idle_after_stop");

  // Speaker.stop() must leave the Buzzer alone.
  check(M5.Buzzer.tone(2000.0f), "buzzer_restart");
  delay(30);
  M5.Speaker.stop();
  delay(80);
  check(!M5.Speaker.isPlaying(), "speaker_stop_public_stopped");
  check(M5.Buzzer.isPlaying(), "speaker_stop_keeps_buzzer");
  M5.Buzzer.stop();
  delay(80);
  check(!M5.Buzzer.isPlaying(), "buzzer_stop_after_speaker_stop");

  // Speaker.end() must retire the Buzzer tone.
  check(M5.Buzzer.tone(1500.0f), "end_test_start");
  delay(30);
  check(M5.Buzzer.isPlaying(), "end_test_playing");
  M5.Speaker.end();
  delay(50);
  check(!M5.Buzzer.isPlaying(), "speaker_end_stops_buzzer");

  Serial.printf("BUZZER4 AFTER_END t=%u\n", (unsigned)millis());
  Serial.printf("BUZZER4 RESULT fail=%d\n", g_fail);
  Serial.flush();
}

void loop()
{
  M5.update();
  M5.delay(10);
}
