// Host-level ASan A/B harness for m5stack/M5GFX PR #482.
// Each test name is run in a separate process so a base-build ASan abort or
// hang does not hide other results.
#include <M5GFX.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdarg>
#include <string>
#include <vector>

using namespace lgfx;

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

struct TestSprite : public LGFX_Sprite
{
};

struct TestFbPanel : public Panel_FrameBufferBase
{
  std::vector<uint8_t> data;
  std::vector<uint8_t*> rows;
  int w = 0, h = 0, bytes = 0;

  TestFbPanel(int width, int height, color_depth_t depth)
    : w(width), h(height)
  {
    auto cfg = config();
    cfg.panel_width = cfg.memory_width = width;
    cfg.panel_height = cfg.memory_height = height;
    cfg.offset_rotation = 0;
    cfg.readable = true;
    cfg.bus_shared = false;
    config(cfg);
    setColorDepth(depth);
    bytes = (depth & color_depth_t::bit_mask) >> 3;
    data.assign((size_t)w * h * bytes, 0);
    rows.resize(h);
    for (int y = 0; y < h; ++y) rows[y] = &data[(size_t)y * w * bytes];
    _lines_buffer = rows.data();
    _fb_lines = (uint16_t)h;
    _fb_stride = (size_t)w * bytes;
  }

  bool init(bool use_reset) override { return Panel_FrameBufferBase::init(use_reset); }
  void* getBuffer() const override { return const_cast<uint8_t*>(data.data()); }
  void* getBuffer(size_t index) const override { return index == 0 ? const_cast<uint8_t*>(data.data()) : nullptr; }
  size_t getBufferCount() const override { return 1; }
  bool setDrawBufferIndex(size_t index) override { _draw_buffer = index; return index == 0; }
};

static uint32_t pattern_color(int x, int y)
{
  return (uint32_t)(((x * 37 + y * 71 + 17) & 0x7F) << 16
                  | ((x * 13 + y * 29 + 5) & 0x7F) << 8
                  | ((x * 7 + y * 53 + 3) & 0x7F));
}

static void fill_pattern(LGFXBase& g, int w, int h)
{
  g.startWrite();
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
      g.drawPixel(x, y, pattern_color(x, y));
  g.endWrite();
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

// 1. Valid writePixels lengths still write pixels normally.
static void test_write_valid()
{
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    TestSprite a, b;
    if (!create_sprite(a, depth, 16, 8, 0) || !create_sprite(b, depth, 16, 8, 0))
    { fail("createSprite failed"); return; }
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
    {
      if (px(a, i, 0) != px(b, i, 0))
      {
        fail("valid writePixels depth=%d x=%d got=%08x expect=%08x",
             (int)depth, i, (unsigned)px(a, i, 0), (unsigned)px(b, i, 0));
        break;
      }
    }
    if (canvas_hash(a) != canvas_hash(b))
      fail("valid writePixels depth=%d canvas differs from reference", (int)depth);
  }
}

// 2. writePixels/pushPixels/writePixelsDMA/pushPixelsDMA/writeIndexedPixels
//    with len <= 0 must be a complete no-op (no OOB access, no pixel change).
static void test_write_nonpositive(int len)
{
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    for (int rot : {1, 3, 5, 7, 2, 4, 6, 0})
    {
      TestSprite s;
      if (!create_sprite(s, depth, 16, 8, rot)) { fail("createSprite failed"); return; }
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
        fail("len=%d depth=%d rot=%d canvas changed (%08x -> %08x)",
             len, (int)depth, rot, (unsigned)before, (unsigned)after);
    }
  }
  // Also check a framebuffer panel, including rotated cases.
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    for (int rot : {0, 1, 3, 5, 7})
    {
      TestFbPanel p(16, 8, depth);
      LGFX_Device d;
      d.setPanel(&p);
      if (!d.init_without_reset(false)) { fail("fb init failed"); return; }
      d.setRotation(rot);
      fill_pattern(d, d.width(), d.height());
      uint32_t before = canvas_hash(d);
      alignas(16) static uint8_t buf[64];
      static rgb888_t data[4];
      static RGBColor palette[256];
      std::memset(buf, 0xFF, sizeof(buf));
      d.writePixels((const void*)buf, len, false);
      d.writePixels((const uint16_t*)buf, len, false);
      d.writePixels((const rgb888_t*)buf, len);
      d.writePixelsDMA((const void*)buf, len, false);
      d.writePixelsDMA((const uint16_t*)buf, len, false);
      d.writePixelsDMA((const rgb888_t*)buf, len);
      d.pushPixels((void*)buf, len, false);
      d.pushPixels((const uint16_t*)buf, len, false);
      d.pushPixels(data, len);
      d.pushPixelsDMA((void*)buf, len, false);
      d.pushPixelsDMA((const uint16_t*)buf, len, false);
      d.pushPixelsDMA(data, len);
      d.writeIndexedPixels(buf, palette, len, 8);
      uint32_t after = canvas_hash(d);
      if (before != after)
        fail("fb len=%d depth=%d rot=%d canvas changed (%08x -> %08x)",
             len, (int)depth, rot, (unsigned)before, (unsigned)after);
    }
  }
}

// 3. scroll() with dy == scroll height and dx != 0: clear only the scroll
//    rect and never write below it.
static void test_scroll_edge(int rot)
{
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    TestSprite s;
    if (!create_sprite(s, depth, 32, 32, rot)) { fail("createSprite failed"); return; }
    fill_pattern(s, s.width(), s.height());
    std::vector<uint32_t> baseline(s.width() * s.height());
    for (int y = 0; y < s.height(); ++y)
      for (int x = 0; x < s.width(); ++x)
        baseline[y * s.width() + x] = px(s, x, y);
    const int RX = 5, RY = 4, RW = 12, RH = 8;
    s.setScrollRect(RX, RY, RW, RH);
    s.setBaseColor(0xFFFFFFu);
    s.scroll(3, RH);
    for (int y = 0; y < s.height(); ++y)
      for (int x = 0; x < s.width(); ++x)
      {
        bool inside = (x >= RX && x < RX + RW && y >= RY && y < RY + RH);
        if (inside)
        {
          if (!is_white(s, x, y))
            fail("scroll edge depth=%d rot=%d inside (%d,%d) not cleared", (int)depth, rot, x, y);
        }
        else if (px(s, x, y) != baseline[y * s.width() + x])
        {
          fail("scroll edge depth=%d rot=%d outside (%d,%d) changed %08x -> %08x",
               (int)depth, rot, x, y, (unsigned)baseline[y * s.width() + x],
               (unsigned)px(s, x, y));
        }
      }
  }
}

// 4. scroll() beyond the scroll rect while a smaller clip rect is active:
//    the whole scroll rect must be cleared (ignoring the clip rect), and
//    nothing outside the scroll rect may change.
static void test_scroll_beyond_clip()
{
  const int DXs[] = { 0, 21, -21, 0, 21, -21 };
  const int DYs[] = { 17, 0, 0, -17, 17, -17 };
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    for (int rot : {0, 1, 3, 5, 7})
    {
      for (int ci = 0; ci < 6; ++ci)
      {
        TestSprite s;
        if (!create_sprite(s, depth, 32, 32, rot)) { fail("createSprite failed"); return; }
        fill_pattern(s, s.width(), s.height());
        std::vector<uint32_t> baseline(s.width() * s.height());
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
            if (inside)
            {
              if (!is_white(s, x, y) && bad++ < 3)
                fail("scroll clip depth=%d rot=%d dx=%d dy=%d inside (%d,%d) not cleared",
                     (int)depth, rot, DXs[ci], DYs[ci], x, y);
            }
            else if (px(s, x, y) != baseline[y * s.width() + x] && bad++ < 3)
              fail("scroll clip depth=%d rot=%d dx=%d dy=%d outside (%d,%d) changed",
                   (int)depth, rot, DXs[ci], DYs[ci], x, y);
          }
        if (bad) fail("scroll clip depth=%d rot=%d dx=%d dy=%d mismatches=%d",
                      (int)depth, rot, DXs[ci], DYs[ci], bad);
      }
    }
  }
}

// 5. Same clipped scroll-edge behavior on a framebuffer device panel.
static void test_scroll_fb()
{
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    for (int rot : {0, 1, 3, 5, 7})
    {
      // dy == height, dx != 0, internal rect
      {
        TestFbPanel p(32, 32, depth);
        LGFX_Device d;
        d.setPanel(&p);
        if (!d.init_without_reset(false)) { fail("fb init failed"); return; }
        d.setRotation(rot);
        fill_pattern(d, d.width(), d.height());
        std::vector<uint32_t> baseline(d.width() * d.height());
        for (int y = 0; y < d.height(); ++y)
          for (int x = 0; x < d.width(); ++x)
            baseline[y * d.width() + x] = px(d, x, y);
        const int RX = 5, RY = 4, RW = 12, RH = 8;
        d.setScrollRect(RX, RY, RW, RH);
        d.setBaseColor(0xFFFFFFu);
        d.scroll(3, RH);
        for (int y = 0; y < d.height(); ++y)
          for (int x = 0; x < d.width(); ++x)
          {
            bool inside = (x >= RX && x < RX + RW && y >= RY && y < RY + RH);
            if (inside ? !is_white(d, x, y)
                       : px(d, x, y) != baseline[y * d.width() + x])
              fail("fb scroll edge depth=%d rot=%d (%d,%d) mismatch", (int)depth, rot, x, y);
          }
      }
      // beyond rect with smaller clip rect
      {
        TestFbPanel p(32, 32, depth);
        LGFX_Device d;
        d.setPanel(&p);
        if (!d.init_without_reset(false)) { fail("fb init failed"); return; }
        d.setRotation(rot);
        fill_pattern(d, d.width(), d.height());
        std::vector<uint32_t> baseline(d.width() * d.height());
        for (int y = 0; y < d.height(); ++y)
          for (int x = 0; x < d.width(); ++x)
            baseline[y * d.width() + x] = px(d, x, y);
        const int RX = 4, RY = 4, RW = 20, RH = 16;
        d.setScrollRect(RX, RY, RW, RH);
        d.setClipRect(8, 8, 6, 6);
        d.setBaseColor(0xFFFFFFu);
        d.scroll(0, 17);
        for (int y = 0; y < d.height(); ++y)
          for (int x = 0; x < d.width(); ++x)
          {
            bool inside = (x >= RX && x < RX + RW && y >= RY && y < RY + RH);
            if (inside ? !is_white(d, x, y)
                       : px(d, x, y) != baseline[y * d.width() + x])
              fail("fb scroll clip depth=%d rot=%d (%d,%d) mismatch", (int)depth, rot, x, y);
          }
      }
    }
  }
}

// 6. Empty scroll rect and normal small scroll: no change / expected result.
static void test_scroll_normal_and_empty()
{
  // Empty scroll rect must be a no-op.
  {
    TestSprite s;
    if (!create_sprite(s, rgb565_2Byte, 20, 12, 0)) { fail("createSprite failed"); return; }
    fill_pattern(s, s.width(), s.height());
    uint32_t before = canvas_hash(s);
    s.setScrollRect(5, 5, 0, 10);
    s.scroll(3, 4);
    s.setScrollRect(5, 5, 10, 0);
    s.scroll(-3, -4);
    s.setScrollRect(0, 0, 0, 0);
    s.scroll(0, 0);
    if (canvas_hash(s) != before) fail("empty scroll rect changed pixels");
  }
  // Normal dx>0, dy>0 scroll reference model.
  {
    TestSprite s;
    if (!create_sprite(s, rgb565_2Byte, 20, 12, 0)) { fail("createSprite failed"); return; }
    fill_pattern(s, s.width(), s.height());
    std::vector<uint32_t> baseline(s.width() * s.height());
    for (int y = 0; y < s.height(); ++y)
      for (int x = 0; x < s.width(); ++x)
        baseline[y * s.width() + x] = px(s, x, y);
    s.setScrollRect(0, 0, 20, 12);
    s.setBaseColor(0xFFFFFFu);
    s.scroll(3, 2);
    for (int y = 0; y < 12; ++y)
      for (int x = 0; x < 20; ++x)
      {
        if ((y < 2 || x < 3) ? !is_white(s, x, y)
                             : px(s, x, y) != baseline[(y - 2) * 20 + (x - 3)])
          fail("normal scroll mismatch at (%d,%d)", x, y);
      }
  }
  // Normal scroll digest to compare base vs head for unchanged paths.
  uint32_t digest = 2166136261u;
  for (color_depth_t depth : {rgb565_2Byte, rgb888_3Byte, rgb332_1Byte})
  {
    for (int rot : {0, 1, 2, 3, 5, 7})
    {
      TestSprite s;
      if (!create_sprite(s, depth, 24, 18, rot)) { fail("createSprite failed"); return; }
      fill_pattern(s, s.width(), s.height());
      s.setScrollRect(2, 2, s.width() - 4, s.height() - 4);
      s.setBaseColor(0xFFFFFFu);
      s.scroll(3, 2);
      digest ^= canvas_hash(s); digest *= 16777619u;
      s.scroll(-1, -3);
      digest ^= canvas_hash(s); digest *= 16777619u;
    }
  }
  printf("NORMAL_SCROLL_DIGEST %08x\n", (unsigned)digest);
}

int main(int argc, char** argv)
{
  if (argc < 2) { printf("usage: test <name>\n"); return 2; }
  std::string name = argv[1];
  if (name == "write_valid") test_write_valid();
  else if (name == "write_zero") test_write_nonpositive(0);
  else if (name == "write_negative") test_write_nonpositive(-1);
  else if (name == "scroll_edge") test_scroll_edge(0);
  else if (name == "scroll_edge_rot") test_scroll_edge(1);
  else if (name == "scroll_beyond_clip") test_scroll_beyond_clip();
  else if (name == "scroll_fb") test_scroll_fb();
  else if (name == "scroll_normal") test_scroll_normal_and_empty();
  else { printf("unknown test %s\n", name.c_str()); return 2; }
  printf("%s %s failures=%d\n", name.c_str(), g_failures ? "FAIL" : "PASS", g_failures);
  return g_failures ? 1 : 0;
}
