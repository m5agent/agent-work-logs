#include <M5GFX.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdarg>
#include <vector>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

using namespace lgfx;

static M5GFX display;
static int g_failures = 0;

static void fail(const char* fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  std::vprintf(fmt, ap);
  va_end(ap);
  std::printf("\n");
  std::fflush(stdout);
  ++g_failures;
}

struct TestSprite : public LGFX_Sprite {};

static uint32_t pattern_color(int x, int y)
{
  return (uint32_t)(((x * 37 + y * 71 + 17) & 0x7F) << 16
                  | ((x * 13 + y * 29 + 5) & 0x7F) << 8
                  | ((x * 7 + y * 53 + 3) & 0x7F));
}

static void fill_pattern_area(LGFXBase& g, int x0, int y0, int w, int h)
{
  g.startWrite();
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
      g.drawPixel(x0 + x, y0 + y, pattern_color(x, y));
  g.endWrite();
}

static void fill_pattern(LGFXBase& g, int w, int h)
{
  fill_pattern_area(g, 0, 0, w, h);
}

static uint32_t px(LGFXBase& g, int x, int y)
{
  return g.readPixelRGB(x, y).get();
}

static bool is_white(LGFXBase& g, int x, int y)
{
  return px(g, x, y) == 0xFFFFFFu;
}

static uint32_t canvas_hash(LGFXBase& g)
{
  uint32_t h = 2166136261u;
  int w = g.width(), hh = g.height();
  for (int y = 0; y < hh; ++y)
    for (int x = 0; x < w; ++x)
    {
      h ^= px(g, x, y);
      h *= 16777619u;
    }
  return h;
}

static bool create_sprite(TestSprite& s, color_depth_t depth, int w, int h, int rot)
{
  s.setColorDepth(depth);
  if (!s.createSprite(w, h)) return false;
  s.setRotation(rot);
  return true;
}

static int run_write_valid()
{
  int local = 0;
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    TestSprite a, b;
    if (!create_sprite(a, depth, 16, 8, 0) || !create_sprite(b, depth, 16, 8, 0))
    { fail("createSprite failed"); return 1; }
    a.fillScreen(0);
    b.fillScreen(0);
    static rgb888_t data[4] = {
      rgb888_t(255, 255, 255), rgb888_t(255, 255, 255),
      rgb888_t(255, 255, 255), rgb888_t(255, 255, 255)
    };
    a.startWrite();
    a.setAddrWindow(0, 0, 16, 8);
    a.writePixels(data, 4);
    a.endWrite();
    b.startWrite();
    b.setAddrWindow(0, 0, 16, 8);
    for (int i = 0; i < 4; ++i) b.drawPixel(i, 0, 0xFFFFFFu);
    b.endWrite();
    for (int i = 0; i < 16; ++i)
      if (px(a, i, 0) != px(b, i, 0))
      {
        fail("valid writePixels depth=%d x=%d", (int)depth, i);
        ++local;
        break;
      }
    if (canvas_hash(a) != canvas_hash(b))
    {
      fail("valid writePixels depth=%d canvas differs", (int)depth);
      ++local;
    }
  }
  return local;
}

static int run_write_nonpositive(int len)
{
  int local = 0;
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    for (int rot : {1, 3, 5, 7, 2, 4, 6, 0})
    {
      TestSprite s;
      if (!create_sprite(s, depth, 16, 8, rot)) { fail("createSprite failed"); return local + 1; }
      fill_pattern(s, s.width(), s.height());
      uint32_t before = canvas_hash(s);
      alignas(16) static uint8_t buf[64];
      static rgb888_t data[4];
      static RGBColor palette[256];
      std::memset(buf, 0xFF, sizeof(buf));
      s.writePixels((const void*)buf, len, false);
      s.writePixels((const uint16_t*)buf, len, false);
      s.writePixels((const rgb888_t*)buf, len);
      s.writePixelsDMA((const void*)buf, len, false);
      s.writePixelsDMA((const uint16_t*)buf, len, false);
      s.writePixelsDMA((const rgb888_t*)buf, len);
      s.pushPixels((void*)buf, len, false);
      s.pushPixels((const uint16_t*)buf, len, false);
      s.pushPixels(data, len);
      s.pushPixelsDMA((void*)buf, len, false);
      s.pushPixelsDMA((const uint16_t*)buf, len, false);
      s.pushPixelsDMA(data, len);
      s.writeIndexedPixels(buf, palette, len, 8);
      uint32_t after = canvas_hash(s);
      if (before != after)
      {
        fail("sprite len=%d depth=%d rot=%d changed", len, (int)depth, rot);
        ++local;
      }
    }
  }
  {
    display.setRotation(0);
    display.fillScreen(0);
    fill_pattern_area(display, 26, 26, 88, 68);
    static RGBColor baseline[88 * 68];
    display.readRectRGB(26, 26, 88, 68, baseline);
    static uint8_t buf[64];
    static rgb888_t data[4];
    static RGBColor palette[256];
    std::memset(buf, 0xFF, sizeof(buf));
    display.writePixels((const void*)buf, len, false);
    display.writePixels((const uint16_t*)buf, len, false);
    display.writePixels((const rgb888_t*)buf, len);
    display.writePixelsDMA((const void*)buf, len, false);
    display.writePixelsDMA((const uint16_t*)buf, len, false);
    display.writePixelsDMA((const rgb888_t*)buf, len);
    display.pushPixels((void*)buf, len, false);
    display.pushPixels((const uint16_t*)buf, len, false);
    display.pushPixels(data, len);
    display.pushPixelsDMA((void*)buf, len, false);
    display.pushPixelsDMA((const uint16_t*)buf, len, false);
    display.pushPixelsDMA(data, len);
    display.writeIndexedPixels(buf, palette, len, 8);
    int bad = 0;
    for (int y = 0; y < 68; ++y)
      for (int x = 0; x < 88; ++x)
      {
        if (px(display, 26 + x, 26 + y) != baseline[y * 88 + x].get())
        {
          if (bad < 3) fail("display len=%d changed at (%d,%d)", len, 26 + x, 26 + y);
          ++bad;
        }
      }
    local += bad ? 1 : 0;
  }
  return local;
}

static int run_scroll_edge_sprite()
{
  int local = 0;
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    for (int rot : {0, 1, 2, 3})
    {
      TestSprite s;
      if (!create_sprite(s, depth, 32, 32, rot)) { fail("createSprite failed"); return local + 1; }
      fill_pattern(s, s.width(), s.height());
      std::vector<uint32_t> baseline((size_t)s.width() * s.height());
      for (int y = 0; y < s.height(); ++y)
        for (int x = 0; x < s.width(); ++x)
          baseline[y * s.width() + x] = px(s, x, y);
      const int RX = 5, RY = 4, RW = 12, RH = 8;
      s.setScrollRect(RX, RY, RW, RH);
      s.setBaseColor(0xFFFFFFu);
      s.scroll(3, RH);
      int bad = 0;
      for (int y = 0; y < s.height(); ++y)
        for (int x = 0; x < s.width(); ++x)
        {
          bool inside = (x >= RX && x < RX + RW && y >= RY && y < RY + RH);
          if (inside ? !is_white(s, x, y)
                     : px(s, x, y) != baseline[y * s.width() + x])
          {
            if (bad < 3)
              fail("sprite edge depth=%d rot=%d (%d,%d)", (int)depth, rot, x, y);
            ++bad;
          }
        }
      if (bad) { fail("sprite edge depth=%d rot=%d mismatches=%d", (int)depth, rot, bad); ++local; }
    }
  }
  return local;
}

static int run_scroll_beyond_clip_sprite()
{
  int local = 0;
  const int DXs[] = { 0, 21, -21 };
  const int DYs[] = { 17, 0, 0 };
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    for (int rot : {0, 1})
    {
      for (int ci = 0; ci < 3; ++ci)
      {
        TestSprite s;
        if (!create_sprite(s, depth, 32, 32, rot)) { fail("createSprite failed"); return local + 1; }
        fill_pattern(s, s.width(), s.height());
        std::vector<uint32_t> baseline((size_t)s.width() * s.height());
        for (int y = 0; y < s.height(); ++y)
          for (int x = 0; x < s.width(); ++x)
            baseline[y * s.width() + x] = px(s, x, y);
        const int RX = 4, RY = 4, RW = 20, RH = 16;
        s.setScrollRect(RX, RY, RW, RH);
        s.setClipRect(8, 8, 6, 6);
        s.setBaseColor(0xFFFFFFu);
        s.scroll(DXs[ci], DYs[ci]);
        int bad = 0;
        for (int y = 0; y < s.height(); ++y)
          for (int x = 0; x < s.width(); ++x)
          {
            bool inside = (x >= RX && x < RX + RW && y >= RY && y < RY + RH);
            if (inside ? !is_white(s, x, y)
                       : px(s, x, y) != baseline[y * s.width() + x])
            {
              if (bad < 3) fail("sprite clip depth=%d rot=%d dx=%d dy=%d (%d,%d)",
                                (int)depth, rot, DXs[ci], DYs[ci], x, y);
              ++bad;
            }
          }
        if (bad) { fail("sprite clip depth=%d rot=%d dx=%d dy=%d mismatches=%d",
                        (int)depth, rot, DXs[ci], DYs[ci], bad); ++local; }
      }
    }
  }
  return local;
}

static const int SX = 26, SY = 26, SW = 88, SH = 68;
static const int RX = 30, RY = 30, RW = 80, RH = 60;
static RGBColor baseline[88 * 68];

static int run_scroll_display(bool beyond_clip, bool normal)
{
  int local = 0;
  display.setRotation(0);
  display.setClipRect(0, 0, display.width(), display.height());
  display.fillScreen(0);
  fill_pattern_area(display, SX, SY, SW, SH);
  display.readRectRGB(SX, SY, SW, SH, baseline);
  display.setScrollRect(RX, RY, RW, RH);
  display.setBaseColor(0xFFFFFFu);
  int dx = 0, dy = 0;
  if (normal) { dx = 5; dy = 4; }
  else if (beyond_clip)
  {
    display.setClipRect(RX + 10, RY + 10, 20, 20);
    dx = 0; dy = RH + 1;
  }
  else { dx = 3; dy = RH; }
  display.scroll(dx, dy);
  int bad = 0;
  for (int y = 0; y < SH; ++y)
    for (int x = 0; x < SW; ++x)
    {
      int ax = SX + x, ay = SY + y;
      bool inside = (ax >= RX && ax < RX + RW && ay >= RY && ay < RY + RH);
      uint32_t got = px(display, ax, ay);
      bool ok;
      if (normal)
      {
        uint32_t expect;
        if (!inside) expect = baseline[y * SW + x].get();
        else if (ay < RY + dy || (ax < RX + dx && ay < RY + RH)) expect = 0xFFFFFFu;
        else expect = baseline[(y - dy) * SW + (x - dx)].get();
        ok = (got == expect);
      }
      else if (inside)
        ok = (got == 0xFFFFFFu);
      else
        ok = (baseline[y * SW + x].get() == got);
      if (!ok)
      {
        if (bad < 5) fail("display %s (%d,%d) got=%06x", normal ? "normal" : beyond_clip ? "clip" : "edge",
                          ax, ay, (unsigned)got);
        ++bad;
      }
    }
  display.setClipRect(0, 0, display.width(), display.height());
  if (bad) { fail("display %s mismatches=%d", normal ? "normal" : beyond_clip ? "clip" : "edge", bad); ++local; }
  return local;
}

struct TestResult { const char* name; int failures; };

extern "C" void app_main(void)
{
  TestResult results[10];
  int nres = 0, total_fail = 0;

  bool ok = display.init();
  printf("PR482 init=%d board=%u width=%d height=%d lgfx=%d.%d.%d\n",
         ok ? 1 : 0, (unsigned)display.getBoard(), (int)display.width(), (int)display.height(),
         LGFX_VERSION_MAJOR, LGFX_VERSION_MINOR, LGFX_VERSION_PATCH);
  std::fflush(stdout);
  display.setBrightness(255);
  display.setRotation(0);
  vTaskDelay(pdMS_TO_TICKS(200));

  struct Case { const char* name; int kind; };
  static const Case cases[] = {
    { "write_valid", 0 },
    { "scroll_normal_display", 1 },
    { "scroll_edge_display", 4 },
    { "scroll_beyond_clip_display", 5 },
    { "scroll_beyond_clip_sprite", 3 },
    { "scroll_edge_sprite", 2 },
    { "write_zero", 6 },
    { "write_negative", 7 },
  };
  for (const auto& c : cases)
  {
    printf("PR482 RUN %s\n", c.name); std::fflush(stdout);
    int f = 0;
    switch (c.kind)
    {
      case 0: f = run_write_valid(); break;
      case 1: f = run_scroll_display(false, true); break;
      case 2: f = run_scroll_edge_sprite(); break;
      case 3: f = run_scroll_beyond_clip_sprite(); break;
      case 4: f = run_scroll_display(false, false); break;
      case 5: f = run_scroll_display(true, false); break;
      case 6: f = run_write_nonpositive(0); break;
      case 7: f = run_write_nonpositive(-1); break;
    }
    results[nres++] = { c.name, f };
    total_fail += f;
    printf("PR482 RESULT %s %s failures=%d\n", c.name, f ? "FAIL" : "PASS", f);
    std::fflush(stdout);
  }

  display.setRotation(0);
  display.fillScreen(0);
  int w = display.width(), h = display.height();
  int barw = w / (nres > 0 ? nres : 1);
  for (int i = 0; i < nres; ++i)
  {
    uint32_t c = results[i].failures ? 0xFF0000u : 0x00FF00u;
    display.fillRect(i * barw, h / 4, barw - 2, h / 2, c);
  }
  display.display();
  printf("PR482 SUMMARY tests=%d fail=%d\n", nres, total_fail);
  printf("PR482 DONE\n");
  std::fflush(stdout);
  while (true) vTaskDelay(pdMS_TO_TICKS(1000));
}
