// M5GFX PR #457 probe: default path (no setBufferCount) must allocate one DSI
// frame buffer, expose only index 0, and keep the pre-PR memory footprint.
#include <M5GFX.h>
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_ops.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

M5GFX display;

void setup(void)
{
  Serial.begin(115200);
  delay(1500);
  const size_t free_before = ESP.getFreePsram();
  const bool ok = display.init();
  const size_t free_after = ESP.getFreePsram();
  Serial.printf("DEFAULT_INIT ok=%d board=%d requested=%u free_before=%u free_after=%u delta=%ld\n",
                ok, (int)display.getBoard(), (unsigned)display.getBufferCount(),
                (unsigned)free_before, (unsigned)free_after,
                (long)free_before - (long)free_after);
  if (!ok) { Serial.println("DEFAULT_FAIL"); Serial.flush(); return; }
  auto* panel = static_cast<lgfx::Panel_DSI*>(display.getPanel());
  Serial.printf("DEFAULT_PANEL count=%u b0=%p b1=%p b2=%p handle=%p\n",
                (unsigned)panel->getBufferCount(), panel->getBuffer(0), panel->getBuffer(1),
                panel->getBuffer(2), panel->getPanelHandle());
  display.fillScreen(0x001F);
  Serial.printf("DEFAULT_DRAW first=%04x\n", static_cast<uint16_t*>(panel->getBuffer(0))[0]);
  Serial.println("DEFAULT_DONE");
  Serial.flush();
  delay(8000);
}

void loop(void) { delay(1000); }
