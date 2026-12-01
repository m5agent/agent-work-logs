// Clean public-channel (2400 Hz) vs Buzzer (2000 Hz) mixing check.
#include <M5Unified.h>

static int16_t g_pub[2000];  // 100 periods of 2400 Hz at 48000 Hz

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
  for (int i = 0; i < 2000; ++i) { g_pub[i] = ((i / 10) & 1) ? 12000 : -12000; }

  Serial.printf("BUZZER4 PUB_BEGIN\n");
  M5.Speaker.playRaw(g_pub, 2000, 48000, false, ~0u, 0);
  for (int i = 0; i < 150; ++i) { M5.update(); delay(10); }
  Serial.printf("BUZZER4 PUB_END pub=%d\n", M5.Speaker.isPlaying() ? 1 : 0);

  Serial.printf("BUZZER4 MIX_BEGIN\n");
  M5.Buzzer.tone(2000.0f);
  for (int i = 0; i < 150; ++i) { M5.update(); delay(10); }
  Serial.printf("BUZZER4 MIX_END pub=%d buzzer=%d\n",
                M5.Speaker.isPlaying() ? 1 : 0, M5.Buzzer.isPlaying() ? 1 : 0);

  Serial.printf("BUZZER4 AFTER_BEGIN\n");
  M5.Buzzer.stop();
  for (int i = 0; i < 150; ++i) { M5.update(); delay(10); }
  Serial.printf("BUZZER4 AFTER_END pub=%d buzzer=%d\n",
                M5.Speaker.isPlaying() ? 1 : 0, M5.Buzzer.isPlaying() ? 1 : 0);

  M5.Speaker.stop();
  Serial.printf("BUZZER4 RESULT\n");
  Serial.flush();
}

void loop()
{
  M5.update();
  M5.delay(10);
}
