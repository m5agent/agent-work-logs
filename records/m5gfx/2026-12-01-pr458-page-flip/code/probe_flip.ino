// M5GFX PR #458 probe: page flipping on Tab5 through the new public API
// (M5GFX::setDrawBuffer / M5GFX::setVisibleBuffer, 2 DPI frame buffers).
// Target: M5Tab5 (ESP32-P4, ILI9881C) under Arduino-ESP32 3.3.13 / IDF 5.5.x.
#include <M5Unified.h>
#include <esp_lcd_panel_ops.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

static uint32_t sum16(const void* p, size_t count)
{
  auto v = static_cast<const uint16_t*>(p);
  uint32_t s = 0;
  for (size_t i = 0; i < count; ++i) { s = (s * 131) + v[i]; }
  return s;
}

static lgfx::Panel_DSI* panel;
static void* b0;
static void* b1;

static void dump(const char* tag, size_t draw, size_t vis)
{
  Serial.printf("%s draw=%u visible=%u getBuffer==b%u b0_first=%04x b1_first=%04x b0_csum=%08x b1_csum=%08x\n",
                tag, (unsigned)draw, (unsigned)vis,
                (unsigned)draw,
                static_cast<uint16_t*>(b0)[0], static_cast<uint16_t*>(b1)[0],
                sum16(b0, 4096), sum16(b1, 4096));
}

void setup(void)
{
  Serial.begin(115200);
  delay(1500);

  M5.Display.setBufferCount(2);   // documented: before begin()
  M5.begin();

  panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());
  if (panel == nullptr) { Serial.println("NO_DSI_PANEL"); Serial.flush(); return; }
  b0 = panel->getBuffer(0);
  b1 = panel->getBuffer(1);
  Serial.printf("BEGIN requested=%u allocated=%u b0=%p b1=%p handle=%p getBuffer=%p\n",
                (unsigned)M5.Display.getBufferCount(), (unsigned)panel->getBufferCount(),
                b0, b1, panel->getPanelHandle(), panel->getBuffer());
  if (b0 == nullptr || b1 == nullptr || panel->getPanelHandle() == nullptr) {
    Serial.println("ALLOC_FAIL"); Serial.flush(); return;
  }

  // Out-of-range indices must be rejected and leave the draw target unchanged.
  const bool bad_draw = M5.Display.setDrawBuffer(2);
  const bool bad_vis  = M5.Display.setVisibleBuffer(2);
  const bool bad_draw9 = M5.Display.setDrawBuffer(9);
  Serial.printf("REJECT draw2=%d vis2=%d draw9=%d getBuffer==b0=%d\n",
                bad_draw, bad_vis, bad_draw9, panel->getBuffer() == b0);

  // A) draw and show buffer 0 (blue).
  const bool a_draw = M5.Display.setDrawBuffer(0);
  M5.Display.fillScreen(0x001F);
  const uint32_t t0 = micros();
  const bool a_show = M5.Display.setVisibleBuffer(0);
  const uint32_t a_us = micros() - t0;
  dump("A_DRAW_SHOW_B0", 0, 0);
  Serial.printf("SHOW_A setDraw=%d setVisible=%d us=%u\n", a_draw, a_show, a_us);
  Serial.flush();
  delay(6000);

  // B) draw into buffer 1 and show it. Buffer 0 must not change.
  const uint32_t b0_before = sum16(b0, 4096);
  const bool b_draw = M5.Display.setDrawBuffer(1);
  M5.Display.fillScreen(0x07E0);
  const uint32_t t1 = micros();
  const bool b_show = M5.Display.setVisibleBuffer(1);
  const uint32_t b_us = micros() - t1;
  dump("B_DRAW_SHOW_B1", 1, 1);
  Serial.printf("SHOW_B setDraw=%d setVisible=%d us=%u b0_csum_before=%08x b0_csum_after=%08x\n",
                b_draw, b_show, b_us, b0_before, sum16(b0, 4096));
  Serial.flush();
  delay(6000);

  // C) draw the back buffer (0, red) while buffer 1 is scanned, do not show it.
  //    The captured frame must stay green and b1 must not change.
  const uint32_t b1_before = sum16(b1, 4096);
  const bool c_draw = M5.Display.setDrawBuffer(0);
  M5.Display.fillScreen(0xF800);
  dump("C_BACKDRAW_B0_NOT_SHOWN", 0, 1);
  Serial.printf("SHOW_C setDraw=%d b1_csum_before=%08x b1_csum_after=%08x\n",
                c_draw, b1_before, sum16(b1, 4096));
  Serial.flush();
  delay(6000);

  // D) show the red buffer 0.
  const uint32_t t2 = micros();
  const bool d_show = M5.Display.setVisibleBuffer(0);
  const uint32_t d_us = micros() - t2;
  dump("D_SHOW_B0", 0, 0);
  Serial.printf("SHOW_D setVisible=%d us=%u\n", d_show, d_us);
  Serial.flush();
  delay(6000);

  // E) a run of page flips: draw into the back buffer, show it, alternate.
  uint32_t ok = 0, fail = 0, us_min = 0xFFFFFFFF, us_max = 0, us_sum = 0;
  const uint16_t colors[2] = { 0xFFE0, 0x001F }; // yellow / blue
  size_t back = 1;
  const uint32_t flips = 24;
  const uint32_t t_all = micros();
  for (uint32_t i = 0; i < flips; ++i) {
    if (!M5.Display.setDrawBuffer(back)) { ++fail; }
    M5.Display.fillScreen(colors[i & 1]);
    const uint32_t t = micros();
    const bool shown = M5.Display.setVisibleBuffer(back);
    const uint32_t dt = micros() - t;
    if (shown) { ++ok; } else { ++fail; }
    if (dt < us_min) { us_min = dt; }
    if (dt > us_max) { us_max = dt; }
    us_sum += dt;
    back ^= 1;
  }
  const uint32_t total_us = micros() - t_all;
  Serial.printf("FLIPS n=%u ok=%u fail=%u us_min=%u us_max=%u us_avg=%u total_us=%u fps_x100=%u\n",
                (unsigned)flips, ok, fail, us_min, us_max,
                ok ? (us_sum / ok) : 0, total_us,
                total_us ? (unsigned)((uint64_t)flips * 100000000ULL / total_us) : 0);
  // End on a known colour so the captured frame can be compared with the marker.
  M5.Display.setDrawBuffer(back);
  M5.Display.fillScreen(0x07E0);          // green
  const uint32_t t3 = micros();
  const bool e_show = M5.Display.setVisibleBuffer(back);
  const uint32_t e_us = micros() - t3;
  dump("E_FINAL_SHOW", back, back);
  Serial.printf("SHOW_E setVisible=%d us=%u back=%u\n", e_show, e_us, (unsigned)back);
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(8000);
}

void loop(void) { delay(1000); }
