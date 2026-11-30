// M5GFX PR #457 probe: request two DSI frame buffers before init, verify the
// allocated count/pointers and switch the DSI scanout between buffer 1 and 0.
// Target: M5Tab5 (ESP32-P4, ILI9881C) under Arduino-ESP32 3.3.13.
#include <M5GFX.h>
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_ops.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

M5GFX display;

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

  const size_t free_before = ESP.getFreePsram();
  display.setBufferCount(2);
  const unsigned requested = display.getBufferCount();
  const bool ok = display.init();
  const size_t free_after = ESP.getFreePsram();
  Serial.printf("INIT ok=%d board=%d requested=%u free_before=%u free_after=%u delta=%ld\n",
                ok, (int)display.getBoard(), requested,
                (unsigned)free_before, (unsigned)free_after,
                (long)free_before - (long)free_after);
  if (!ok) { Serial.println("INIT_FAIL"); Serial.flush(); return; }

  auto* panel = static_cast<lgfx::Panel_DSI*>(display.getPanel());
  auto handle = panel->getPanelHandle();
  auto cfg = panel->config();
  void* b0 = panel->getBuffer(0);
  void* b1 = panel->getBuffer(1);
  void* b2 = panel->getBuffer(2);
  Serial.printf("PANEL native=%dx%d logical=%dx%d count=%u b0=%p b1=%p b2=%p handle=%p\n",
                (int)cfg.panel_width, (int)cfg.panel_height,
                (int)display.width(), (int)display.height(),
                (unsigned)panel->getBufferCount(), b0, b1, b2, handle);
  Serial.printf("GET buffer=%p equals0=%d b1_minus_b0=%ld\n",
                panel->getBuffer(), panel->getBuffer() == b0,
                (long)((uint8_t*)b1 - (uint8_t*)b0));
  if (b0 == nullptr || b1 == nullptr || handle == nullptr) {
    Serial.println("ALLOC_FAIL");
    Serial.flush();
    return;
  }

  const size_t pixels = (size_t)cfg.panel_width * cfg.panel_height;

  // M5GFX drawing must land in buffer 0 (getBuffer()).
  display.fillScreen(0x001F);  // blue
  Serial.printf("DRAW_B0 csum=%08x first=%04x\n",
                sum16(b0, 64), static_cast<uint16_t*>(b0)[0]);

  // Fill buffer 1 solid red and show it.
  auto p1 = static_cast<uint16_t*>(b1);
  for (size_t i = 0; i < pixels; ++i) { p1[i] = 0xF800; }
  esp_lcd_panel_draw_bitmap(handle, 0, 0, cfg.panel_width, cfg.panel_height, b1);
  Serial.printf("SHOW_B1 handle=%p b1=%p\n", handle, b1);
  Serial.flush();
  delay(5000);

  // Draw green through M5GFX into buffer 0 and show buffer 0.
  display.fillScreen(0x07E0);  // green
  esp_lcd_panel_draw_bitmap(handle, 0, 0, cfg.panel_width, cfg.panel_height, b0);
  Serial.printf("SHOW_B0 b0=%p csum=%08x\n", b0, sum16(b0, 64));
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(10000);
}

void loop(void) { delay(1000); }
