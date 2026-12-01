// M5GFX #456 final check: run the PR #458 snippet verbatim on merged develop.
// Public API only: setBufferCount, setDrawBuffer, setVisibleBuffer. No direct
// esp_lcd_panel_draw_bitmap() call and no access to _lines_buffer.
// Target: M5Tab5 (ESP32-P4, DSI) under Arduino-ESP32 3.3.13 / IDF 5.5.6.
#include <M5Unified.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

static lgfx::Panel_DSI* panel;
static void* b[2];

static uint32_t hash16(const void* p, size_t count)
{
  auto v = static_cast<const uint16_t*>(p);
  uint32_t s = 0;
  for (size_t i = 0; i < count; ++i) { s = (s * 131) + v[i]; }
  return s;
}

struct ProbeScene { uint16_t bg, fg; };

static const ProbeScene scenes[6] = {
  { 0x07E0, 0xF800 }, // green bg, red centre
  { 0x001F, 0xFFE0 }, // blue bg, yellow centre
  { 0xF800, 0x07E0 }, // red bg, green centre
  { 0xFFE0, 0x001F }, // yellow bg, blue centre
  { 0x07FF, 0xF81F }, // cyan bg, magenta centre
  { 0xF81F, 0x07FF }, // magenta bg, cyan centre
};

static void drawScene(uint16_t bg, uint16_t fg)
{
  const int w = M5.Display.width();
  const int h = M5.Display.height();
  M5.Display.fillScreen(bg);
  M5.Display.fillRect(w / 4, h / 4, w / 2, h / 2, fg);
}

void setup(void)
{
  Serial.begin(115200);
  delay(1500);

  // Snippet line 1: request two buffers before begin().
  M5.Display.setBufferCount(2);
  M5.begin();

  panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());
  if (panel == nullptr) { Serial.println("NO_DSI_PANEL"); Serial.flush(); return; }
  b[0] = panel->getBuffer(0);
  b[1] = panel->getBuffer(1);
  Serial.printf("BEGIN requested=%u allocated=%u b0=%p b1=%p handle=%p\n",
                (unsigned)M5.Display.getBufferCount(), (unsigned)panel->getBufferCount(),
                b[0], b[1], panel->getPanelHandle());
  if (b[0] == nullptr || b[1] == nullptr || panel->getPanelHandle() == nullptr) {
    Serial.println("ALLOC_FAIL"); Serial.flush(); return;
  }

  // Phase 1: the snippet, slowed only by a capture delay after each show.
  size_t back = 1;
  for (int i = 0; i < 6; ++i) {
    const size_t other = back ^ 1;
    const uint32_t other_before = hash16(b[other], 4096);

    const bool drew = M5.Display.setDrawBuffer(back);
    drawScene(scenes[i].bg, scenes[i].fg);
    const uint32_t drawn = hash16(b[back], 4096);
    const uint32_t other_after = hash16(b[other], 4096);

    const uint32_t t = micros();
    const bool shown = M5.Display.setVisibleBuffer(back);
    const uint32_t us = micros() - t;

    Serial.printf("ITER i=%d back=%u setDraw=%d getBufferIsBack=%d setVisible=%d us=%u"
                  " drawn=%08x other=%08x other_before=%08x other_after=%08x\n",
                  i, (unsigned)back, drew, panel->getBuffer() == b[back], shown, us,
                  drawn, hash16(b[other], 4096), other_before, other_after);
    Serial.printf("FRAME %d back=%u bg=%04x fg=%04x\n", i, (unsigned)back, scenes[i].bg, scenes[i].fg);
    Serial.flush();
    delay(3000);
    if (shown) { back ^= 1; }
  }

  // Phase 2: tight flip loop, same shape, no delays.
  uint32_t ok = 0, fail = 0, us_min = 0xFFFFFFFF, us_max = 0, us_sum = 0;
  const uint16_t colors[2] = { 0xFC00, 0x03E0 };
  back = 1;
  const uint32_t n = 60;
  const uint32_t t_all = micros();
  for (uint32_t i = 0; i < n; ++i) {
    if (!M5.Display.setDrawBuffer(back)) { ++fail; }
    M5.Display.fillScreen(colors[i & 1]);
    const uint32_t t = micros();
    const bool shown = M5.Display.setVisibleBuffer(back);
    const uint32_t dt = micros() - t;
    if (shown) { ++ok; back ^= 1; } else { ++fail; }
    if (dt < us_min) { us_min = dt; }
    if (dt > us_max) { us_max = dt; }
    us_sum += dt;
  }
  const uint32_t total_us = micros() - t_all;
  Serial.printf("FLIPS n=%u ok=%u fail=%u us_min=%u us_max=%u us_avg=%u total_us=%u\n",
                (unsigned)n, ok, fail, us_min, us_max, ok ? (us_sum / ok) : 0, total_us);

  // Leave a single-colour frame that is easy to identify in the capture.
  M5.Display.setDrawBuffer(back);
  M5.Display.fillScreen(0xF81F);
  const uint32_t t3 = micros();
  const bool last = M5.Display.setVisibleBuffer(back);
  const uint32_t us3 = micros() - t3;
  Serial.printf("FINAL back=%u shown=%d us=%u b0=%08x b1=%08x\n",
                (unsigned)back, last, us3, hash16(b[0], 4096), hash16(b[1], 4096));
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(8000);
}

void loop(void) { delay(1000); }
