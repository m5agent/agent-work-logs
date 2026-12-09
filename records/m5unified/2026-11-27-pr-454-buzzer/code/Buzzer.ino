// Virtual-device validation sketch for m5stack/M5Unified PR #454 (M5.Buzzer).
// Target: Cardputer-ADV (ESP32-S3FN8, 8 MB flash, no PSRAM), internal ES8311 I2S speaker.
#include <M5Unified.h>

static int g_fail = 0;

static void check(bool ok, const char* name)
{
  Serial.printf("BUZZER %s %s\n", name, ok ? "PASS" : "FAIL");
  if (!ok) { ++g_fail; }
}

static int16_t g_public[64];

static void make_public_tone(void)
{
  // 2205 Hz square at 44100 Hz: 10 low samples, 10 high samples, 64 samples total.
  for (int i = 0; i < 64; ++i)
  {
    g_public[i] = ((i / 10) & 1) ? 12000 : -12000;
  }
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

  Serial.printf("BUZZER board=%d enabled=%d fail=%d\n",
                (int)M5.getBoard(), M5.Buzzer.isEnabled() ? 1 : 0, g_fail);
  check(M5.Buzzer.isEnabled(), "enabled");
  check(!M5.Buzzer.isPlaying(), "idle_at_start");

  // Argument rejection must not disturb the idle state.
  check(!M5.Buzzer.tone(0.0f), "reject_freq_0");
  check(!M5.Buzzer.tone(1000.0f, 0), "reject_duration_0");
  check(!M5.Buzzer.isPlaying(), "idle_after_rejects");

  // Continuous tone: public-channel state must stay untouched.
  check(M5.Buzzer.tone(2000.0f), "continuous_start");
  delay(30);
  check(M5.Buzzer.isPlaying(), "continuous_playing");
  check(M5.Speaker.getPlayingChannels() == 0, "continuous_public_count_0");
  check(!M5.Speaker.isPlaying(), "continuous_public_isplaying_false");
  M5.Buzzer.stop();
  delay(50);
  check(!M5.Buzzer.isPlaying(), "continuous_stopped");

  // Finite tone: duration timing.
  const uint32_t t0 = M5.millis();
  check(M5.Buzzer.tone(1000.0f, 150), "finite_start");
  delay(50);
  check(M5.Buzzer.isPlaying(), "finite_playing_50ms");
  while (M5.Buzzer.isPlaying() && (M5.millis() - t0) < 1000) { M5.update(); delay(1); }
  const uint32_t elapsed = M5.millis() - t0;
  Serial.printf("BUZZER finite_elapsed_ms=%u\n", (unsigned)elapsed);
  check(elapsed >= 130 && elapsed <= 300, "finite_timing");

  // A public channel keeps playing while the buzzer starts and stops.
  make_public_tone();
  check(M5.Speaker.playRaw(g_public, 64, 44100, false, ~0u, 0), "public_start");
  delay(30);
  check(M5.Speaker.getPlayingChannels() == 1, "public_count_1");
  check(M5.Buzzer.tone(2000.0f, 300), "buzzer_with_public_start");
  delay(50);
  check(M5.Speaker.getPlayingChannels() == 1, "public_count_1_with_buzzer");
  check(M5.Speaker.isPlaying(), "public_isplaying_with_buzzer");
  const uint32_t t1 = M5.millis();
  while (M5.Buzzer.isPlaying() && (M5.millis() - t1) < 1000) { M5.update(); delay(1); }
  delay(50);
  check(M5.Speaker.getPlayingChannels() == 1, "public_survives_buzzer_end");

  // Speaker.stop() is documented to leave the buzzer alone.
  check(M5.Buzzer.tone(2000.0f), "buzzer_restart");
  delay(30);
  check(M5.Buzzer.isPlaying(), "buzzer_playing_before_speaker_stop");
  M5.Speaker.stop();
  delay(50);
  check(!M5.Speaker.isPlaying(), "speaker_stop_public_stopped");
  check(M5.Buzzer.isPlaying(), "speaker_stop_keeps_buzzer");
  M5.Buzzer.stop();
  delay(50);
  check(!M5.Buzzer.isPlaying(), "buzzer_stop_after_speaker_stop");

  // Audio window for the PCM capture: 2 kHz for 2000 ms. Nothing else is
  // played after this, so the capture tail is the pure 2 kHz tone.
  Serial.printf("BUZZER AUDIO_BEGIN\n");
  Serial.flush();
  check(M5.Buzzer.tone(2000.0f, 2000), "audio_tone_start");
  for (int i = 0; i < 260; ++i) { M5.update(); delay(10); }
  Serial.printf("BUZZER AUDIO_DONE\n");
  Serial.flush();

  // Speaker.end() must also retire the buzzer tone.
  check(M5.Buzzer.tone(1500.0f), "end_test_start");
  delay(30);
  check(M5.Buzzer.isPlaying(), "end_test_playing");
  M5.Speaker.end();
  delay(50);
  check(!M5.Buzzer.isPlaying(), "speaker_end_stops_buzzer");

  Serial.printf("BUZZER RESULT fail=%d\n", g_fail);
  Serial.flush();
}

void loop()
{
  M5.update();
  M5.delay(10);
}
