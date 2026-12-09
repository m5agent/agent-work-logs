// m5stack/M5Unified PR #454 @ ff36680 - external Speaker output enablement.
// Core2 virtual device, cfg.internal_spk=false + external Module RCA (M-Bus I2S).
// No audio capture profile exists for this board: enablement/playback state only.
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
  cfg.internal_spk = false;
  cfg.internal_mic = false;
  cfg.external_speaker.module_rca = true;
  cfg.serial_baudrate = 0;
  M5.begin(cfg);
  delay(300);

  Serial.printf("BUZZER5 board=%d spk_pin_cfg=%d enabled=%d\n",
                (int)M5.getBoard(), (int)M5.Speaker.config().pin_data_out,
                M5.Buzzer.isEnabled() ? 1 : 0);

  const bool t1 = M5.Buzzer.tone(1000.0f, 150);
  const uint32_t ms1 = wait_idle(5000);
  Serial.printf("BUZZER5 ext_finite started=%d idle_after_ms=%u playing_after=%d\n",
                t1 ? 1 : 0, (unsigned)ms1, M5.Buzzer.isPlaying() ? 1 : 0);

  const bool t2 = M5.Buzzer.tone(2000.0f);
  delay(100);
  const bool p2 = M5.Buzzer.isPlaying();
  M5.Buzzer.stop();
  const uint32_t ms2 = wait_idle(5000);
  Serial.printf("BUZZER5 ext_continuous started=%d playing_100ms=%d stop_idle_after_ms=%u\n",
                t2 ? 1 : 0, p2 ? 1 : 0, (unsigned)ms2);

  Serial.printf("BUZZER5 RESULT\n");
  Serial.flush();
}

void loop()
{
  M5.update();
  M5.delay(10);
}
