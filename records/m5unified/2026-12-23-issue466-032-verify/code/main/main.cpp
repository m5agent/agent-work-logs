#include <M5Unified.h>
extern "C" void app_main(void)
{
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.update();
}
