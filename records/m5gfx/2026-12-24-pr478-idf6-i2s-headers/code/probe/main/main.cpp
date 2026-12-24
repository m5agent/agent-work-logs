// M5GFX PR #478 build probe: ESP-IDF 6.1 with esp_driver_i2s removed from
// M5GFX COMPONENT_REQUIRES, then auto-detect/init on the virtual Core2.
#include <M5GFX.h>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static M5GFX display;

extern "C" void app_main(void)
{
  printf("PR478_PROBE_BOOT\n");
  fflush(stdout);
  auto cfg = display.getDetectConfig();
  cfg.fallback_board = lgfx::boards::board_M5StackCore2;
  display.setDetectConfig(cfg);
  bool ok = display.init();
  int w = (int)display.width();
  int h = (int)display.height();
  unsigned board = (unsigned)display.getBoard();
  printf("PR478_PROBE_INIT ok=%d board=%u width=%d height=%d\n", ok, board, w, h);
  fflush(stdout);
  if (ok && w > 0 && h > 0) {
    display.fillScreen(0x000033);
    display.fillRect(0, 0, w / 2, h, 0xF800);
    display.drawRect(0, 0, w, h, 0xFFFF);
    display.setTextColor(0xFFFF);
    display.setTextSize(1);
    display.setCursor(6, 6);
    display.printf("PR478 IDF6 no-i2s");
    display.setCursor(6, 18);
    display.printf("board=%u %dx%d", board, w, h);
    display.display();
  }
  printf("PR478_PROBE_DONE ok=%d board=%u width=%d height=%d\n", ok, board, w, h);
  fflush(stdout);
  for (;;) { vTaskDelay(pdMS_TO_TICKS(1000)); }
}
