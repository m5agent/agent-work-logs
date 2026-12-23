#include <M5GFX.h>

static const char* kVersion = "0.3.2";
static M5GFX display;

extern "C" void app_main(void)
{
  bool ok = display.init();
  uint8_t board = display.getBoard();
  int32_t w = display.width();
  int32_t h = display.height();
  printf("smoke: M5GFX %s LGFX %d.%d.%d\n", kVersion,
         LGFX_VERSION_MAJOR, LGFX_VERSION_MINOR, LGFX_VERSION_PATCH);
  printf("init=%d board=%u width=%d height=%d\n", ok ? 1 : 0,
         (unsigned)board, (int)w, (int)h);
  display.setBrightness(200);
  display.fillScreen(0x000033);
  display.fillRect(0, 0, w / 2, h, 0xF800);
  display.drawRect(0, 0, w, h, 0xFFFF);
  display.setTextColor(0xFFFF);
  display.setTextSize(1);
  display.setCursor(6, 6);
  display.printf("M5GFX %s", kVersion);
  display.setCursor(6, 18);
  display.printf("init=%d board=%u", ok ? 1 : 0, (unsigned)board);
  display.setCursor(6, 30);
  display.printf("%dx%d", (int)w, (int)h);
  fflush(stdout);
  while (true) { vTaskDelay(pdMS_TO_TICKS(1000)); }
}
