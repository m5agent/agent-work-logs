// Minimal M5GFX + ESP-IDF runtime check for StickS3.
// init -> autodetect -> draw -> idle with vTaskDelay (so the task watchdog stays fed).
#include <M5GFX.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static M5GFX display;

extern "C" void app_main(void) {
  bool ok = display.init();
  ESP_LOGI("m5gfx-check", "M5GFX_INIT_OK=%d W=%d H=%d", (int)ok, (int)display.width(), (int)display.height());
  display.setRotation(0);
  display.setBrightness(200);
  display.fillScreen(TFT_BLUE);
  display.fillRect(8, 8, 119, 40, TFT_RED);
  display.fillRect(8, 56, 119, 40, TFT_GREEN);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.drawString("IDF6 OK", 20, 120);
  ESP_LOGI("m5gfx-check", "M5GFX_DRAW_DONE");
  int i = 0;
  for (;;) {
    display.fillCircle(67, 180, 10, (i % 2) ? TFT_YELLOW : TFT_MAGENTA);
    ESP_LOGI("m5gfx-check", "M5GFX_TICK=%d", i);
    vTaskDelay(pdMS_TO_TICKS(1000));
    ++i;
  }
}
