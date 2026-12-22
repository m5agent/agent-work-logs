#include <M5GFX.h>
#include <cstdio>
int main() {
  static M5GFX gfx;
  bool ok = gfx.init();
  printf("init=%d width=%d height=%d\n", (int)ok, (int)gfx.width(), (int)gfx.height());
  return (ok && gfx.width() == 480 && gfx.height() == 480) ? 0 : 1;
}
