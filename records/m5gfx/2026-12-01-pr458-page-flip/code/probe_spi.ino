// M5GFX PR #458 regression probe: non-DSI board (CoreS3, SPI ST7789).
// The DSI buffer API must return false everywhere and leave the normal
// single-framebuffer display path unchanged.
#include <M5Unified.h>

void setup(void)
{
  Serial.begin(115200);
  delay(1500);
  M5.begin();

  const bool d0 = M5.Display.setDrawBuffer(0);
  const bool d1 = M5.Display.setDrawBuffer(1);
  const bool v0 = M5.Display.setVisibleBuffer(0);
  const bool v1 = M5.Display.setVisibleBuffer(1);
  Serial.printf("SPI draw0=%d draw1=%d vis0=%d vis1=%d\n", d0, d1, v0, v1);
  M5.Display.fillScreen(0x001F);   // blue
  Serial.println("SHOW_SPI1");
  Serial.flush();
  delay(5000);
  M5.Display.fillScreen(0xF800);   // red
  Serial.println("SHOW_SPI2");
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(6000);
}

void loop(void) { delay(1000); }
