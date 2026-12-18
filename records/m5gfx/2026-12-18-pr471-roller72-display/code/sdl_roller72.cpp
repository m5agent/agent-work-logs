#include <M5GFX.h>
#include <cstdio>
int main() {
  M5GFX display;
  m5gfx::detect_config_t cfg;
  cfg.fixed_board = m5gfx::board_t::board_M5Roller72;
  display.setDetectConfig(cfg);
  if (!display.init()) { std::printf("init failed\n"); return 1; }
  std::printf("board=%d fixed=%d\n", (int)display.getBoard(), (int)display.getFixedBoard());
  for (int r = 0; r < 8; ++r) {
    display.setRotation(r);
    std::printf("rot %d: %dx%d\n", r, (int)display.width(), (int)display.height());
  }
  return 0;
}
