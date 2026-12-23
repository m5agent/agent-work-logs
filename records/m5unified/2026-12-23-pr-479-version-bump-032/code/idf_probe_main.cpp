// M5Unified PR #479 runtime probe: prints the compiled library version macro
// and board detection on a virtual device, then idles.
#include <M5Unified.h>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

extern "C" void app_main(void)
{
  printf("PR479_PROBE_BOOT M5UNIFIED=%d.%d.%d\n",
         M5UNIFIED_VERSION_MAJOR, M5UNIFIED_VERSION_MINOR, M5UNIFIED_VERSION_PATCH);
  fflush(stdout);

  auto cfg = M5.config();
  M5.begin(cfg);
  printf("PR479_PROBE_BEGIN board=%d display=%dx%d\n",
         (int)M5.getBoard(), (int)M5.Display.width(), (int)M5.Display.height());
  fflush(stdout);
  printf("PR479_PROBE_DONE\n");
  fflush(stdout);
  for (;;) { vTaskDelay(pdMS_TO_TICKS(1000)); }
}
