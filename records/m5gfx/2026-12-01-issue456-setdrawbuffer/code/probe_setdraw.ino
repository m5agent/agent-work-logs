// Scratch prototype probe for the `setDrawBuffer(i)` idea in m5stack/M5GFX#456.
// Local, unmerged change: Panel_DSI::setDrawBuffer() rebuilds the per-line pointer
// table from _frame_buffers[index], and getBuffer() reports the bound buffer.
// Checks that M5GFX's own drawing follows the switch and that scanout matches.
#include <M5Unified.h>
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_ops.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

static uint32_t sum16(const void* p, size_t count)
{
  auto v = static_cast<const uint16_t*>(p);
  uint32_t s = 0;
  for (size_t i = 0; i < count; ++i) { s = (s * 131) + v[i]; }
  return s;
}

void setup(void)
{
  Serial.begin(115200);
  delay(1500);

  M5.Display.setBufferCount(2);          // documented call, before begin()
  M5.begin();

  auto* panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());
  if (panel == nullptr) { Serial.println("NO_DSI_PANEL"); Serial.flush(); return; }
  auto handle = panel->getPanelHandle();
  auto cfg = panel->config();
  void* b0 = panel->getBuffer(0);
  void* b1 = panel->getBuffer(1);
  Serial.printf("BEGIN allocated=%u b0=%p b1=%p handle=%p draw=%p\n",
                (unsigned)panel->getBufferCount(), b0, b1, handle, panel->getBuffer());
  if (b0 == nullptr || b1 == nullptr || handle == nullptr) {
    Serial.println("ALLOC_FAIL"); Serial.flush(); return;
  }

  // 1) Default draw target is buffer 0.
  M5.Display.fillScreen(0x001F);         // blue
  const uint32_t b1_before = sum16(b1, 4096);
  Serial.printf("DRAW_B0 draw=%p equals_b0=%d b0_first=%04x b1_csum_before=%08x b1_csum_after=%08x\n",
                panel->getBuffer(), panel->getBuffer() == b0,
                static_cast<uint16_t*>(b0)[0], b1_before, sum16(b1, 4096));

  // 2) Bind drawing to buffer 1; M5GFX must land there, buffer 0 must not change.
  const uint32_t b0_before = sum16(b0, 4096);
  const bool switch1 = panel->setDrawBuffer(1);
  M5.Display.fillScreen(0x07E0);         // green
  Serial.printf("DRAW_B1 switched=%d draw=%p equals_b1=%d b1_first=%04x b0_csum_before=%08x b0_csum_after=%08x\n",
                switch1, panel->getBuffer(), panel->getBuffer() == b1,
                static_cast<uint16_t*>(b1)[0], b0_before, sum16(b0, 4096));
  esp_lcd_panel_draw_bitmap(handle, 0, 0, cfg.panel_width, cfg.panel_height, b1);
  Serial.println("SHOW_B1");
  Serial.flush();
  delay(8000);

  // 3) Bind back to buffer 0; buffer 1 must keep the green fill.
  const uint32_t b1_green = sum16(b1, 4096);
  const bool switch0 = panel->setDrawBuffer(0);
  M5.Display.fillScreen(0xF800);         // red
  Serial.printf("DRAW_B0_AGAIN switched=%d draw=%p equals_b0=%d b0_first=%04x b1_csum_before=%08x b1_csum_after=%08x\n",
                switch0, panel->getBuffer(), panel->getBuffer() == b0,
                static_cast<uint16_t*>(b0)[0], b1_green, sum16(b1, 4096));
  esp_lcd_panel_draw_bitmap(handle, 0, 0, cfg.panel_width, cfg.panel_height, b0);
  Serial.println("SHOW_B0");
  Serial.flush();
  delay(8000);

  // 4) Out-of-range and pre-init rejection.
  const bool bad2 = panel->setDrawBuffer(2);
  const bool bad9 = panel->setDrawBuffer(9);
  Serial.printf("REJECT index2=%d index9=%d draw=%p equals_b0=%d\n",
                bad2, bad9, panel->getBuffer(), panel->getBuffer() == b0);
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(10000);
}

void loop(void) { delay(1000); }
