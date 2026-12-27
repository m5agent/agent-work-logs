#include <M5GFX.h>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static M5GFX display;

static void draw_bars(int w, int h)
{
  display.fillScreen(0x0000);
  for (int x = 0; x < w; ++x)
  {
    uint16_t c = (((x / 8) & 1) == 0) ? 0xF800 : 0x07E0;
    display.fillRect(x, 0, 1, h, c);
  }
  display.fillRect(0, 100, w, 2, 0x001F);
  display.fillRect(0, 400, w, 2, 0xFFE0);
  display.fillRect(0, 0, 2, h, 0xFFFF);
  display.fillRect(w - 4, 0, 4, h, 0xFFFF);
  display.fillRect(0, 0, w, 2, 0xFFFF);
  display.fillRect(0, h - 4, w, 4, 0xFFFF);
  display.display();
}

extern "C" void app_main(void)
{
  bool ok = display.init();
  int w = display.width();
  int h = display.height();
  unsigned board = (unsigned)display.getBoard();
  printf("PR479 init=%d board=%u width=%d height=%d lgfx=%d.%d.%d\n",
         ok ? 1 : 0, board, w, h,
         LGFX_VERSION_MAJOR, LGFX_VERSION_MINOR, LGFX_VERSION_PATCH);
  display.setBrightness(255);
  display.setRotation(0);
  vTaskDelay(pdMS_TO_TICKS(300));

  draw_bars(w, h);
  printf("PR479 STAGE0_DONE\n");
  fflush(stdout);
  vTaskDelay(pdMS_TO_TICKS(3000));

  display.setRotation(1);
  int rw = display.width();
  int rh = display.height();
  display.fillScreen(0x0000);
  display.fillRect(0, 0, 60, 30, 0xF800);
  display.fillRect(100, 50, 40, 20, 0x07E0);
  display.fillRect(300, 100, 80, 10, 0xFFFF);
  display.fillRect(rw - 20, rh - 20, 20, 20, 0xFFE0);
  display.display();
  printf("PR479 STAGE1_DONE rot=%u rw=%d rh=%d\n", (unsigned)display.getRotation(), rw, rh);
  fflush(stdout);
  vTaskDelay(pdMS_TO_TICKS(3000));

  display.setRotation(0);
  display.fillScreen(0x0000);
  display.display();
  printf("PR479 TOUCH_READY\n");
  fflush(stdout);

  bool was_down = false;
  lgfx::touch_point_t last = {0,0,0};
  while (true)
  {
    lgfx::touch_point_t raw = {0,0,0};
    lgfx::touch_point_t mapped = {0,0,0};
    uint_fast8_t nraw = display.getTouchRaw(&raw, 1);
    uint_fast8_t nmap = display.getTouch(&mapped, 1);
    bool down = (nmap > 0);
    if (down || was_down)
    {
      if (!was_down || mapped.x != last.x || mapped.y != last.y)
      {
        printf("PR479 TOUCH down=%d nraw=%u nmap=%u raw=%d,%d mapped=%d,%d\n",
               down ? 1 : 0, (unsigned)nraw, (unsigned)nmap,
               (int)raw.x, (int)raw.y, (int)mapped.x, (int)mapped.y);
        fflush(stdout);
        last = mapped;
      }
    }
    was_down = down;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
