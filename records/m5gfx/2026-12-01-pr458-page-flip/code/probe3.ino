// M5GFX PR #458 probe: three DPI frame buffers on Tab5 through the public API.
// Checks setDrawBuffer/setVisibleBuffer for indices 0..2 and that drawing the
// third buffer while another is scanned does not disturb the shown image.
#include <M5Unified.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

static lgfx::Panel_DSI* panel;
static void* b[3];

static void dump(const char* tag, size_t draw, size_t vis)
{
  Serial.printf("%s draw=%u visible=%u getBuffer==b%u first=%04x/%04x/%04x\n",
                tag, (unsigned)draw, (unsigned)vis, (unsigned)draw,
                static_cast<uint16_t*>(b[0])[0],
                static_cast<uint16_t*>(b[1])[0],
                static_cast<uint16_t*>(b[2])[0]);
}

void setup(void)
{
  Serial.begin(115200);
  delay(1500);

  M5.Display.setBufferCount(3);
  M5.begin();

  panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());
  if (panel == nullptr) { Serial.println("NO_DSI_PANEL"); Serial.flush(); return; }
  for (size_t i = 0; i < 3; ++i) { b[i] = panel->getBuffer(i); }
  Serial.printf("BEGIN3 requested=%u allocated=%u b0=%p b1=%p b2=%p getBuffer=%p\n",
                (unsigned)M5.Display.getBufferCount(), (unsigned)panel->getBufferCount(),
                b[0], b[1], b[2], panel->getBuffer());
  if (b[0] == nullptr || b[1] == nullptr || b[2] == nullptr) {
    Serial.println("ALLOC_FAIL"); Serial.flush(); return;
  }

  // A) buffer 0 red
  const bool a0 = M5.Display.setDrawBuffer(0);
  M5.Display.fillScreen(0xF800);
  const uint32_t tA = micros();
  const bool a_show = M5.Display.setVisibleBuffer(0);
  const uint32_t uA = micros() - tA;
  dump("A3_B0", 0, 0);
  Serial.printf("MARK3_A setDraw=%d setVisible=%d us=%u\n", a0, a_show, uA);
  Serial.flush();
  delay(5000);

  // B) buffer 1 green
  const bool b1d = M5.Display.setDrawBuffer(1);
  M5.Display.fillScreen(0x07E0);
  const uint32_t tB = micros();
  const bool b_show = M5.Display.setVisibleBuffer(1);
  const uint32_t uB = micros() - tB;
  dump("B3_B1", 1, 1);
  Serial.printf("MARK3_B setDraw=%d setVisible=%d us=%u\n", b1d, b_show, uB);
  Serial.flush();
  delay(5000);

  // C) buffer 2 blue
  const bool c2d = M5.Display.setDrawBuffer(2);
  M5.Display.fillScreen(0x001F);
  const uint32_t tC = micros();
  const bool c_show = M5.Display.setVisibleBuffer(2);
  const uint32_t uC = micros() - tC;
  dump("C3_B2", 2, 2);
  Serial.printf("MARK3_C setDraw=%d setVisible=%d us=%u\n", c2d, c_show, uC);
  Serial.flush();
  delay(5000);

  // D) draw buffer 0 yellow while buffer 2 is scanned, do not show it
  const bool d0 = M5.Display.setDrawBuffer(0);
  M5.Display.fillScreen(0xFFE0);
  dump("D3_BACKDRAW_B0", 0, 2);
  Serial.printf("MARK3_D setDraw=%d\n", d0);
  Serial.flush();
  delay(5000);

  // E) show buffer 0 yellow
  const uint32_t tE = micros();
  const bool e_show = M5.Display.setVisibleBuffer(0);
  const uint32_t uE = micros() - tE;
  dump("E3_B0", 0, 0);
  Serial.printf("MARK3_E setVisible=%d us=%u\n", e_show, uE);
  Serial.flush();
  delay(5000);

  // F) alternating flips between 1 and 2
  uint32_t ok = 0, fail = 0, us_max = 0, us_sum = 0;
  size_t back = 1;
  for (uint32_t i = 0; i < 18; ++i) {
    if (!M5.Display.setDrawBuffer(back)) { ++fail; }
    M5.Display.fillScreen((i & 1) ? 0x001F : 0x07E0);
    const uint32_t t = micros();
    if (M5.Display.setVisibleBuffer(back)) { ++ok; } else { ++fail; }
    const uint32_t dt = micros() - t;
    if (dt > us_max) { us_max = dt; }
    us_sum += dt;
    back = (back == 1) ? 2 : 1;
  }
  Serial.printf("FLIPS3 n=18 ok=%u fail=%u us_max=%u us_avg=%u\n",
                ok, fail, us_max, ok ? (us_sum / ok) : 0);
  M5.Display.setDrawBuffer(back);
  M5.Display.fillScreen(0xFFE0);   // yellow final
  const bool e2 = M5.Display.setVisibleBuffer(back);
  dump("F3_FINAL", back, back);
  Serial.printf("MARK3_F setVisible=%d back=%u\n", e2, (unsigned)back);
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(6000);
}

void loop(void) { delay(1000); }
