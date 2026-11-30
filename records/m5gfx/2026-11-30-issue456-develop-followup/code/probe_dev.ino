// M5GFX develop (9505373, #457 merged) probe.
// Uses only the public API from the author's snippet on the auto-detected Tab5 path:
//   M5.Display.setBufferCount(2); M5.begin();
//   panel->getBuffer(1); panel->getPanelHandle();
// Checks whether M5GFX's own draw target follows the extra buffer, and whether
// esp_lcd_panel_draw_bitmap() can switch scanout to either buffer.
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

static void fillQuad(void* dst, int w, int h)
{
  auto p = static_cast<uint16_t*>(dst);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const bool right = x >= w / 2;
      const bool bottom = y >= h / 2;
      uint16_t c = bottom ? (right ? 0xFFFF : 0x001F) : (right ? 0x07E0 : 0xF800);
      p[(size_t)y * w + x] = c;
    }
  }
}

void setup(void)
{
  Serial.begin(115200);
  delay(1500);

  const size_t free_before = ESP.getFreePsram();
  M5.Display.setBufferCount(2);          // exactly the documented call, before begin()
  const unsigned requested = M5.Display.getBufferCount();
  M5.begin();
  const size_t free_after = ESP.getFreePsram();

  Serial.printf("BEGIN board=%d requested=%u free_before=%u free_after=%u delta=%ld\n",
                (int)M5.Display.getBoard(), requested, (unsigned)free_before,
                (unsigned)free_after, (long)free_before - (long)free_after);

  auto* panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());
  if (panel == nullptr) { Serial.println("NO_DSI_PANEL"); Serial.flush(); return; }
  auto handle = panel->getPanelHandle();
  auto cfg = panel->config();
  void* b0 = panel->getBuffer(0);
  void* b1 = panel->getBuffer(1);
  void* b2 = panel->getBuffer(2);
  Serial.printf("PANEL native=%dx%d logical=%dx%d allocated=%u b0=%p b1=%p b2=%p handle=%p\n",
                (int)cfg.panel_width, (int)cfg.panel_height,
                (int)M5.Display.width(), (int)M5.Display.height(),
                (unsigned)panel->getBufferCount(), b0, b1, b2, handle);
  Serial.printf("DRAWTARGET buffer=%p equals_b0=%d\n", panel->getBuffer(), panel->getBuffer() == b0);
  if (b0 == nullptr || b1 == nullptr || handle == nullptr) {
    Serial.println("ALLOC_FAIL"); Serial.flush(); return;
  }

  const size_t pixels = (size_t)cfg.panel_width * cfg.panel_height;

  // 1) M5GFX fillScreen with two buffers allocated: which buffer changes?
  const uint32_t b1_before = sum16(b1, 4096);
  M5.Display.fillScreen(0x001F);         // blue
  Serial.printf("MFX_DRAW target=%p b0_first=%04x b1_first=%04x b1_csum_before=%08x b1_csum_after=%08x\n",
                panel->getBuffer(), static_cast<uint16_t*>(b0)[0],
                static_cast<uint16_t*>(b1)[0], b1_before, sum16(b1, 4096));

  // 2) Fill buffer 1 with quadrants and show it (application-owned back buffer).
  fillQuad(b1, cfg.panel_width, cfg.panel_height);
  esp_lcd_panel_draw_bitmap(handle, 0, 0, cfg.panel_width, cfg.panel_height, b1);
  Serial.printf("SHOW_B1 handle=%p b1=%p b1_csum=%08x\n", handle, b1, sum16(b1, 4096));
  Serial.flush();
  delay(5000);

  // 3) Draw magenta through M5GFX into buffer 0 and show buffer 0.
  M5.Display.fillScreen(0xF81F);
  esp_lcd_panel_draw_bitmap(handle, 0, 0, cfg.panel_width, cfg.panel_height, b0);
  Serial.printf("SHOW_B0 b0=%p b0_csum=%08x b1_csum=%08x pixels=%u\n",
                b0, sum16(b0, 4096), sum16(b1, 4096), (unsigned)pixels);
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(10000);
}

void loop(void) { delay(1000); }
