// M5GFX PR #460 probe: *BufferIndex renames + getVisibleBufferIndex().
// Target: M5Tab5 (ESP32-P4, DSI) / CoreS3 (SPI, non-DSI) under
// Arduino-ESP32 3.3.13 / IDF 5.5.6, M5GFX at PR head 3cb3e1d.
// Public API only (M5GFX.h + documented Panel_DSI::getPanelHandle()).
#include <M5Unified.h>
#if defined(CONFIG_IDF_TARGET_ESP32P4)
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_ops.h>
#endif

#ifndef PROBE_BUFFERS
#define PROBE_BUFFERS 2
#endif
#ifndef PROBE_CALLBACK_TEST
#define PROBE_CALLBACK_TEST 0
#endif

static constexpr size_t INVALID = static_cast<size_t>(-1);
#if defined(CONFIG_IDF_TARGET_ESP32P4)
static lgfx::Panel_FrameBufferBase* panel;
static lgfx::Panel_DSI* dsi_panel;
#endif

#if defined(CONFIG_IDF_TARGET_ESP32P4)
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
#endif

// Background, centre square and a white top-left bar that encodes the case number
// so each captured frame is self-identifying. The bar is not part of the buffer test.
static void drawScene(uint16_t bg, uint16_t fg, int mark)
{
  const int w = M5.Display.width();
  const int h = M5.Display.height();
  M5.Display.fillScreen(bg);
  M5.Display.fillRect(w / 4, h / 4, w / 2, h / 2, fg);
  M5.Display.fillRect(0, 0, 8 * mark, 8, 0xFFFF);
}

#if defined(CONFIG_IDF_TARGET_ESP32P4)
static void showIndex(const char* tag, size_t index)
{
  const uint32_t t = micros();
  const bool ok = M5.Display.setVisibleBufferIndex(index);
  const uint32_t us = micros() - t;
  Serial.printf("SHOW %s idx=%u ok=%d us=%u getter=%u panel_getter=%u\n", tag, (unsigned)index,
                ok, us, (unsigned)M5.Display.getVisibleBufferIndex(),
                (unsigned)panel->getVisibleBufferIndex());
}
#endif

void setup(void)
{
  Serial.begin(115200);
  delay(4000);

  // Before init(): not the detected DSI panel yet.
  Serial.printf("PRE getter=%u valid=%d\n", (unsigned)M5.Display.getVisibleBufferIndex(),
                M5.Display.getVisibleBufferIndex() == INVALID);
  const bool pre_set = M5.Display.setVisibleBufferIndex(0);
  Serial.printf("PRE_SET ok=%d getter=%u\n", pre_set,
                (unsigned)M5.Display.getVisibleBufferIndex());

  M5.Display.setBufferCount(PROBE_BUFFERS);  // documented: before begin()
  M5.begin();

#if defined(CONFIG_IDF_TARGET_ESP32P4)
  panel = static_cast<lgfx::Panel_FrameBufferBase*>(M5.Display.getPanel());
  if (panel == nullptr) { Serial.println("NO_PANEL"); Serial.flush(); return; }
  dsi_panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());

  Serial.printf("POST requested=%u allocated=%u getter=%u panel_getter=%u\n",
                (unsigned)M5.Display.getBufferCount(), (unsigned)panel->getBufferCount(),
                (unsigned)M5.Display.getVisibleBufferIndex(),
                (unsigned)panel->getVisibleBufferIndex());
  if (dsi_panel != nullptr) {
    Serial.printf("POST handle=%p fb0=%p fb1=%p fb2=%p\n", dsi_panel->getPanelHandle(),
                  panel->getBuffer(0), panel->getBuffer(1), panel->getBuffer(2));
  }
  delay(200);

  showIndex("SAME0", 0);
#else
  Serial.printf("POST requested=%u getter=%u valid=%d\n",
                (unsigned)M5.Display.getBufferCount(),
                (unsigned)M5.Display.getVisibleBufferIndex(),
                M5.Display.getVisibleBufferIndex() == INVALID);
  delay(200);
#endif

#if defined(CONFIG_IDF_TARGET_ESP32P4)
  // Out-of-range and sentinel arguments: false, recorded index unchanged.
  showIndex("REJECT_COUNT", panel->getBufferCount());
  showIndex("REJECT_INVALID", INVALID);
  showIndex("REJECT_7", 7);

  // Draw into 0 and show it, then flip to 1, repeat same index, then back to 0.
  M5.Display.setDrawBufferIndex(0);
  drawScene(0x001F, 0xFFE0, 1);  // blue bg / yellow centre
  showIndex("SWITCH0", 0);
  Serial.println("FRAME1");
  Serial.flush();
  delay(4000);

  M5.Display.setDrawBufferIndex(1);
  drawScene(0x07E0, 0xF800, 2);  // green bg / red centre
  showIndex("SWITCH1", 1);
  Serial.println("FRAME2");
  Serial.flush();
  delay(4000);

  showIndex("SAME1", 1);         // already shown, no wait

  M5.Display.setDrawBufferIndex(0);
  drawScene(0xF800, 0xFFE0, 3);  // red bg / yellow centre
  showIndex("SWITCHBACK0", 0);
  Serial.println("FRAME3");
  Serial.flush();
  delay(4000);

  if (panel->getBufferCount() >= 3) {
    M5.Display.setDrawBufferIndex(2);
    drawScene(0xFFE0, 0x001F, 4);  // yellow bg / blue centre
    showIndex("SWITCH2", 2);
    Serial.println("FRAME4");
    Serial.flush();
    delay(4000);
  }

  // The distinction the header documents: a valid getter equal to the requested
  // index after false means the wait timed out (request recorded), not "nothing done".
  showIndex("FAIL_NOCHANGE", panel->getBufferCount());  // getter != index
  Serial.printf("CLASS_NOCHANGE got=%u request=%u same=%d\n",
                (unsigned)M5.Display.getVisibleBufferIndex(),
                (unsigned)panel->getBufferCount(),
                M5.Display.getVisibleBufferIndex() == panel->getBufferCount());

#if PROBE_CALLBACK_TEST
  // Replace the library's DPI callbacks, as documented on getPanelHandle().
  esp_lcd_dpi_panel_event_callbacks_t cbs = {};
  cbs.on_vsync = on_vsync_cb;
  cbs.on_frame_buf_complete = on_frame_cb;
  const esp_err_t err = esp_lcd_dpi_panel_register_event_callbacks(
      dsi_panel->getPanelHandle(), &cbs, nullptr);
  Serial.printf("REGISTER err=%d\n", (int)err);

  // Visible is buffer 0 here, so request buffer 1: that is the switching path, not
  // the already-shown fast path.
  M5.Display.setDrawBufferIndex(1);
  drawScene(0x001F, 0xFFE0, 5);
  showIndex("CB_TIMEOUT", 1);   // expect false after ~100 ms, getter == 1 (recorded)
  Serial.printf("CLASS_TIMEOUT got=%u request=1 same=%d\n",
                (unsigned)M5.Display.getVisibleBufferIndex(),
                M5.Display.getVisibleBufferIndex() == 1);
  Serial.println("FRAME5");
  Serial.flush();
  delay(4000);

  showIndex("CB_RETRY", 1);     // same index, expect false after ~100 ms again
  Serial.printf("COUNTS vsync=%u frame=%u\n", (unsigned)vsync_count, (unsigned)frame_count);
#endif
#else
  // Non-DSI path: base defaults must be inert and report the sentinel.
  const bool non_dsi_set = M5.Display.setVisibleBufferIndex(0);
  const bool non_dsi_draw = M5.Display.setDrawBufferIndex(0);
  Serial.printf("NON_DSI set=%d draw=%d getter=%u valid=%d\n", non_dsi_set, non_dsi_draw,
                (unsigned)M5.Display.getVisibleBufferIndex(),
                M5.Display.getVisibleBufferIndex() == INVALID);
  M5.Display.fillScreen(0x001F);
  Serial.println("FRAME1");
  Serial.flush();
  delay(4000);
  M5.Display.fillScreen(0xF800);
  Serial.println("FRAME2");
  Serial.flush();
  delay(4000);
#endif

  Serial.println("PROBE_DONE");
  Serial.flush();
}

void loop(void) { delay(1000); }
