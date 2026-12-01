// M5GFX PR #458 regression probe: default single DPI frame buffer on Tab5.
// No setBufferCount() call; the new API must reject index 1 and leave the
// existing single-buffer drawing/scanout path unchanged.
#include <M5Unified.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

void setup(void)
{
  Serial.begin(115200);
  delay(1500);
  M5.begin();

  auto* panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());
  if (panel == nullptr) { Serial.println("NO_DSI_PANEL"); Serial.flush(); return; }
  void* b0 = panel->getBuffer(0);
  Serial.printf("BEGIN requested=%u allocated=%u b0=%p handle=%p getBuffer=%p\n",
                (unsigned)M5.Display.getBufferCount(), (unsigned)panel->getBufferCount(),
                b0, panel->getPanelHandle(), panel->getBuffer());

  const bool draw0 = M5.Display.setDrawBuffer(0);
  const bool draw1 = M5.Display.setDrawBuffer(1);
  const bool vis1  = M5.Display.setVisibleBuffer(1);
  const bool vis0  = M5.Display.setVisibleBuffer(0);
  M5.Display.fillScreen(0x001F);   // blue
  Serial.printf("SINGLE draw0=%d draw1=%d vis1=%d vis0=%d getBuffer==b0=%d\n",
                draw0, draw1, vis1, vis0, panel->getBuffer() == b0);
  Serial.println("SHOW_SINGLE");
  Serial.flush();
  delay(8000);
  M5.Display.fillScreen(0xF800);   // red
  Serial.println("SHOW_SINGLE2");
  Serial.flush();
  delay(8000);
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(5000);
}

void loop(void) { delay(1000); }
