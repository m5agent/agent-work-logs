// M5GFX #456 follow-up: two questions from huntson's 2026-12-02 comment.
// 1) What happens to setVisibleBuffer() when the app registers its own DPI callback?
// 2) Which kinds of false does setVisibleBuffer() return, and how long does each take?
// Public API plus the documented getPanelHandle() only. Target: M5Tab5 (ESP32-P4, DSI),
// Arduino-ESP32 3.3.13 / IDF 5.5.6, M5GFX develop d18d0bc.
#include <M5Unified.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>
#include <esp_lcd_mipi_dsi.h>

static lgfx::Panel_DSI* panel;
static void* fb[2];

static volatile uint32_t vsync_count = 0;
static volatile uint32_t frame_count = 0;

static bool IRAM_ATTR on_vsync_cb(esp_lcd_panel_handle_t, esp_lcd_dpi_panel_event_data_t*, void*)
{
  ++vsync_count;
  return false;
}

static bool IRAM_ATTR on_frame_cb(esp_lcd_panel_handle_t, esp_lcd_dpi_panel_event_data_t*, void*)
{
  ++frame_count;
  return false;
}

// mark adds a white bar in the top-left, 8 px wide per mark step. It only makes
// each capture self-identifying; it does not take part in the buffer question.
static void drawScene(uint16_t bg, uint16_t fg, int mark)
{
  const int w = M5.Display.width();
  const int h = M5.Display.height();
  M5.Display.fillScreen(bg);
  M5.Display.fillRect(w / 4, h / 4, w / 2, h / 2, fg);
  M5.Display.fillRect(0, 0, 8 * mark, 8, 0xFFFF);
}

static void show(const char* tag, size_t index)
{
  const uint32_t t = micros();
  const bool ok = M5.Display.setVisibleBuffer(index);
  Serial.printf("SHOW %s idx=%u ok=%d us=%u\n", tag, (unsigned)index, ok, micros() - t);
}

void setup(void)
{
  Serial.begin(115200);
  delay(1500);

  M5.Display.setBufferCount(2);   // before M5.begin()
  M5.begin();

  panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());
  if (panel == nullptr) { Serial.println("NO_DSI_PANEL"); Serial.flush(); return; }
  fb[0] = panel->getBuffer(0);
  fb[1] = panel->getBuffer(1);
  Serial.printf("BEGIN requested=%u allocated=%u b0=%p b1=%p handle=%p\n",
                (unsigned)M5.Display.getBufferCount(), (unsigned)panel->getBufferCount(),
                fb[0], fb[1], panel->getPanelHandle());
  if (fb[0] == nullptr || fb[1] == nullptr || panel->getPanelHandle() == nullptr) {
    Serial.println("ALLOC_FAIL"); Serial.flush(); return;
  }
  delay(200);

  // A. false cases while M5GFX still owns the DPI callback.
  // Out of range: nothing done. Same index: already shown, true without waiting.
  show("A_RANGE", 7);
  show("A_ALREADY", 0);

  // B. One ordinary flip to buffer 1. This is the baseline that works today.
  const bool d0 = M5.Display.setDrawBuffer(1);
  drawScene(0x07E0, 0xF800, 1);   // green bg, red centre, mark 1 into buffer 1
  Serial.printf("DRAW B setDraw=%d\n", d0);
  show("B_NORMAL", 1);
  Serial.println("FRAME0");   // expect green/red
  Serial.flush();
  delay(1500);

  // C. Install the app's own callbacks, the shape described in the comment
  //    (they used on_vsync for a diagnostic). IDF keeps one slot per event, so
  //    this replaces the handlers M5GFX bound in init().
  esp_lcd_dpi_panel_event_callbacks_t cbs = {};
  cbs.on_vsync = on_vsync_cb;
  cbs.on_frame_buf_complete = on_frame_cb;
  const esp_err_t err = esp_lcd_dpi_panel_register_event_callbacks(panel->getPanelHandle(), &cbs, nullptr);
  Serial.printf("C_REGISTER err=%d\n", (int)err);

  // C1. Flip to buffer 0 after the replacement. Frame is submitted either way.
  M5.Display.setDrawBuffer(0);
  drawScene(0x001F, 0xFFE0, 2);   // blue bg, yellow centre, mark 2 into buffer 0
  show("C_FLIP0", 0);
  Serial.println("FRAME1");   // expect blue/yellow if the frame was still shown
  Serial.flush();
  delay(1500);

  // C2. Flip back to buffer 1.
  M5.Display.setDrawBuffer(1);
  drawScene(0xFFE0, 0x001F, 3);   // yellow bg, blue centre, mark 3 into buffer 1
  show("C_FLIP1", 1);
  Serial.println("FRAME2");   // expect yellow/blue if the frame was still shown
  Serial.flush();
  delay(1500);

  // C3. The retry the header asks for after a false, with the same index.
  show("C_RETRY", 1);

  Serial.printf("COUNTS vsync=%u frame=%u\n", (unsigned)vsync_count, (unsigned)frame_count);
  delay(500);
  Serial.printf("COUNTS2 vsync=%u frame=%u\n", (unsigned)vsync_count, (unsigned)frame_count);
  Serial.println("PROBE_DONE");
  Serial.flush();
}

void loop(void)
{
  delay(1000);
}
