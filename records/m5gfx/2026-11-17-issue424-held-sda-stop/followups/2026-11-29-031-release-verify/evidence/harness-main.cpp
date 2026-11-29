#include <cstdio>
#include <M5GFX.h>

M5GFX lcd;

extern "C" void app_main(void)
{
  std::printf("SMOKE-BEGIN\n");
  std::fflush(stdout);
  const bool ok = lcd.init();
  std::printf("init=%d board=%d width=%d height=%d\n", ok ? 1 : 0,
              static_cast<int>(lcd.getBoard()), static_cast<int>(lcd.width()), static_cast<int>(lcd.height()));
  std::fflush(stdout);
  if (!ok) return;
  lcd.setBrightness(200);
  lcd.fillScreen(TFT_NAVY);
  lcd.fillRect(0, 0, lcd.width() / 2, lcd.height(), TFT_RED);
  lcd.drawRect(0, 0, lcd.width(), lcd.height(), TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  lcd.setCursor(8, 8);
  lcd.printf("M5GFX 0.3.1\ninit=1\nboard=%d\n%dx%d\n", static_cast<int>(lcd.getBoard()),
             static_cast<int>(lcd.width()), static_cast<int>(lcd.height()));
  std::printf("SMOKE-READY\n");
  std::fflush(stdout);
  while (true) { vTaskDelay(pdMS_TO_TICKS(1000)); }
}
