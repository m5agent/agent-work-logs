// M5GFX PR #457 probe: upper clamp and the three-buffer allocation path.
#include <M5GFX.h>
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_ops.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

M5GFX display;

void setup(void)
{
  Serial.begin(115200);
  delay(1500);
  display.setBufferCount(0);
  const unsigned low = display.getBufferCount();
  display.setBufferCount(9);
  const unsigned high = display.getBufferCount();
  const size_t free_before = ESP.getFreePsram();
  const bool ok = display.init();
  const size_t free_after = ESP.getFreePsram();
  Serial.printf("CLAMP low0=%u high9=%u INIT ok=%d board=%d delta=%ld\n",
                low, high, ok, (int)display.getBoard(),
                (long)free_before - (long)free_after);
  if (!ok) { Serial.println("THREE_FAIL"); Serial.flush(); return; }
  auto* panel = static_cast<lgfx::Panel_DSI*>(display.getPanel());
  Serial.printf("THREE_PANEL count=%u b0=%p b1=%p b2=%p handle=%p\n",
                (unsigned)panel->getBufferCount(), panel->getBuffer(0), panel->getBuffer(1),
                panel->getBuffer(2), panel->getPanelHandle());
  Serial.println("THREE_DONE");
  Serial.flush();
  delay(8000);
}

void loop(void) { delay(1000); }
