#include <M5GFX.h>
#include <esp_log.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <cstdio>

static M5GFX display;

extern "C" void app_main(void)
{
  printf("PROBE start reset_reason=%d\n", (int)esp_reset_reason());
#ifdef PROBE_FIXED_BOARD
  auto cfg = display.getDetectConfig();
  cfg.fixed_board = lgfx::board_M5ChainCaptain;
  display.setDetectConfig(cfg);
  printf("PROBE fixed_board=1\n");
#else
  printf("PROBE fixed_board=0\n");
#endif
  const int64_t t0 = esp_timer_get_time();
  const bool ok = display.init();
  const int64_t t1 = esp_timer_get_time();
  const int board = (int)display.getBoard();
  const int w = (int)display.width();
  const int h = (int)display.height();
  printf("M5GFX_INIT=%d INIT_MS=%lld board=%d width=%d height=%d panel_null=%d\n",
         ok ? 1 : 0, (long long)((t1 - t0) / 1000), board, w, h,
         display.getPanel() == nullptr ? 1 : 0);
  display.fillScreen(0x0000);
  display.setTextColor(0xFFFF);
  display.setTextSize(4);
  display.setTextDatum(middle_center);
  display.drawString("hello", w / 2, h / 2);
  const int64_t t2 = esp_timer_get_time();
  printf("DRAWN board=%d draw_ms=%lld\n", board, (long long)((t2 - t1) / 1000));
  fflush(stdout);
}
