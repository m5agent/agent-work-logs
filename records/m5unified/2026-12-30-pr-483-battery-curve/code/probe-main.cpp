#include <M5Unified.h>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

extern "C" void app_main(void)
{
  printf("PR483PROBE start head\n");
  fflush(stdout);
  auto cfg = M5.config();
  M5.begin(cfg);
  printf("PR483PROBE board=%u\n", (unsigned)M5.getBoard());
  fflush(stdout);
  for (;;) {
    int32_t lv = M5.Power.getBatteryLevel();
    int16_t mv = M5.Power.getBatteryVoltage();
    printf("PR483PROBE mv=%d level=%d\n", (int)mv, (int)lv);
    fflush(stdout);
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}
