#include <M5GFX.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdarg>
#include <string>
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

#define CHECK(cond, name) do { \
  bool ok__ = (cond); \
  printf("PR488 CHECK %s %s\n", name, ok__ ? "PASS" : "FAIL"); \
  std::fflush(stdout); \
  if (!ok__) fail("check failed: %s", name); \
} while (0)

struct ByteBuf
{
  uint8_t data[512];
  uint32_t len = 0;
  void put32(uint32_t x)
  {
    data[len++] = (uint8_t)(x >> 24);
    data[len++] = (uint8_t)(x >> 16);
    data[len++] = (uint8_t)(x >> 8);
    data[len++] = (uint8_t)(x);
  }
};

// Same tiny VLW font layout as the host harness: sorted glyphs 0x41,0x43,0x45.
static ByteBuf make_vlw(uint32_t glyph_count, bool truncate_last_header = false)
{
  struct G { uint16_t code; uint32_t h; uint32_t w; uint32_t adv; int32_t dy; int32_t dx; };
  const G glyphs[3] = {
    {0x0041, 8, 8, 10, 8, 0},
    {0x0043, 8, 8, 10, 8, 0},
    {0x0045, 8, 8, 10, 8, 0},
  };
  ByteBuf b;
  b.put32(glyph_count);
  b.put32(1);
  b.put32(12);
  b.put32(0);
  b.put32(10);
  b.put32(2);
  uint32_t n = glyph_count;
  if (n > 3) n = 3;
  for (uint32_t i = 0; i < n; ++i)
  {
    const G& g = glyphs[i];
    b.put32(g.code);
    b.put32(g.h);
    b.put32(g.w);
    b.put32(g.adv);
    b.put32((uint32_t)g.dy);
    b.put32((uint32_t)g.dx);
    b.put32(0);
    if (truncate_last_header && i + 1 == n && n == glyph_count)
    {
      b.len -= 24;
      return b;
    }
  }
  for (uint32_t i = 0; i < n; ++i)
  {
    for (uint32_t y = 0; y < glyphs[i].h; ++y)
      for (uint32_t x = 0; x < glyphs[i].w; ++x)
        b.data[b.len++] = (uint8_t)(((x + y + i) & 1) ? 0xFF : 0x40);
  }
  return b;
}

struct CountingWrapper : public DataWrapper
{
  const uint8_t* data;
  uint32_t len;
  uint32_t pos = 0;
  int close_calls = 0;
  bool is_open = true;

  explicit CountingWrapper(const ByteBuf& b) : data(b.data), len(b.len) {}

  int read(uint8_t* buf, uint32_t n) override
  {
    if (!is_open || pos >= len) return 0;
    uint32_t avail = len - pos;
    if (avail > n) avail = n;
    memcpy(buf, &data[pos], avail);
    pos += avail;
    return (int)avail;
  }
  void skip(int32_t offset) override { pos = (uint32_t)((int32_t)pos + offset); }
  bool seek(uint32_t offset) override { pos = offset; return is_open; }
  void close(void) override { ++close_calls; is_open = false; }
  int32_t tell(void) override { return (int32_t)pos; }
};

struct TestSprite : public LGFX_Sprite {};

static bool create_sprite(TestSprite& s, int w = 64, int h = 64)
{
  s.setColorDepth(rgb565_2Byte);
  if (!s.createSprite(w, h)) return false;
  s.fillScreen(0);
  s.setTextColor(0xFFFFFF, 0x000000);
  s.setTextDatum(textdatum_t::top_left);
  return true;
}

static uint32_t canvas_hash(LGFXBase& g)
{
  uint32_t h = 2166136261u;
  int w = g.width(), hh = g.height();
  for (int y = 0; y < hh; ++y)
    for (int x = 0; x < w; ++x)
    {
      h ^= g.readPixelRGB(x, y).get();
      h *= 16777619u;
    }
  return h;
}

static void check_reset(const VLWfont& f, const char* name)
{
  printf("PR488 INFO reset_%s gCount=%u yAdv=%u space=%u asc=%d desc=%d maxAsc=%u maxDesc=%u tables=%d%d%d%d%d fontLoaded=%d fontData=%d\n",
         name, (unsigned)f.gCount, (unsigned)f.yAdvance, (unsigned)f.spaceWidth,
         (int)f.ascent, (int)f.descent, (unsigned)f.maxAscent, (unsigned)f.maxDescent,
         f.gUnicode != nullptr, f.gWidth != nullptr, f.gxAdvance != nullptr, f.gdX != nullptr, f.gBitmap != nullptr,
         (int)f._fontLoaded, f._fontData != nullptr);
  std::fflush(stdout);
  CHECK(f.gCount == 0, (std::string(name) + "_gCount0").c_str());
  CHECK(f.yAdvance == 0 && f.spaceWidth == 0, (std::string(name) + "_metrics0").c_str());
  CHECK(f.ascent == 0 && f.descent == 0 && f.maxAscent == 0 && f.maxDescent == 0, (std::string(name) + "_ascent0").c_str());
  CHECK(f.gUnicode == nullptr && f.gWidth == nullptr && f.gxAdvance == nullptr && f.gdX == nullptr && f.gBitmap == nullptr, (std::string(name) + "_tables_null").c_str());
  CHECK(f._fontLoaded == false, (std::string(name) + "_fontLoaded_false").c_str());
  CHECK(f._fontData == nullptr, (std::string(name) + "_fontData_null").c_str());
}

static int run_vlw_tests(uint32_t* out_render_hash)
{
  int start_fail = g_failures;

  ByteBuf valid = make_vlw(3);
  ByteBuf empty = make_vlw(0);
  ByteBuf truncated = make_vlw(2, true);

  // 1) valid load + lookups + metrics
  {
    CountingWrapper w(valid);
    VLWfont f;
    CHECK(f.loadFont(&w), "valid_load");
    CHECK(f._fontLoaded && f.gCount == 3 && f.gUnicode != nullptr, "valid_state");
    FontMetrics m;
    f.getDefaultMetric(&m);
    CHECK(m.baseline == 10 && m.height == 12 && m.y_advance == 12, "valid_default_metric");
    uint16_t idx = 0xBEEF;
    CHECK(f.getUnicodeIndex(0x0041, &idx) && idx == 0, "lookup_first");
    CHECK(f.getUnicodeIndex(0x0045, &idx) && idx == 2, "lookup_last");
    idx = 0xBEEF;
    CHECK(!f.getUnicodeIndex(0x0042, &idx) && idx == 0xBEEF, "lookup_gap_index_unchanged");
    idx = 0xBEEF;
    CHECK(!f.getUnicodeIndex(0x0046, &idx) && idx == 0xBEEF, "lookup_above_index_unchanged");
    idx = 0xBEEF;
    CHECK(!f.getUnicodeIndex(0x0020, &idx) && idx == 0xBEEF, "lookup_below_index_unchanged");
  }

  // 2) normal rendering digest (base/head should match)
  {
    CountingWrapper w(valid);
    VLWfont f;
    CHECK(f.loadFont(&w), "render_load");
    TestSprite s;
    if (!create_sprite(s)) fail("createSprite failed");
    else
    {
      s.setFont(&f);
      s.cp437(false);
      s.drawChar(0x0041, 2, 2);
      s.drawChar(0x0043, 16, 2);
      s.drawChar(0x0045, 30, 2);
      uint32_t h = canvas_hash(s);
      printf("PR488 INFO render_hash=%08x\n", (unsigned)h);
      std::fflush(stdout);
      if (out_render_hash) *out_render_hash = h;
      CHECK(h != 0, "render_hash_nonzero");
    }
    CountingWrapper w2(valid);
    TestSprite s2;
    if (!create_sprite(s2)) fail("createSprite failed");
    else
    {
      CHECK(s2.loadFont(&w2), "sprite_loadfont");
      printf("PR488 INFO sprite_render_hash=%08x\n", (unsigned)canvas_hash(s2));
      std::fflush(stdout);
    }
  }

  // 3) empty font load resets previous state and closes wrappers
  {
    CountingWrapper w1(valid);
    CountingWrapper w2(empty);
    VLWfont f;
    CHECK(f.loadFont(&w1), "zero_count_preload");
    CHECK(!f.loadFont(&w2), "zero_count_false");
    check_reset(f, "zero_count");
    CHECK(w1.close_calls == 1, "zero_count_old_closed_once");
    CHECK(w2.close_calls == 1, "zero_count_new_closed_once");
  }

  // 4) truncated glyph table must fail and clean up (base treats it as success)
  {
    CountingWrapper w(truncated);
    VLWfont f;
    bool ok = f.loadFont(&w);
    printf("PR488 INFO truncated_load_ret=%d close_calls=%d\n", (int)ok, w.close_calls);
    std::fflush(stdout);
    CHECK(!ok, "truncated_table_false");
    check_reset(f, "truncated_table");
    CHECK(w.close_calls == 1, "truncated_table_closed_once");
  }

  // 5) reload with a different wrapper closes the old wrapper
  {
    CountingWrapper w1(valid);
    CountingWrapper w2(valid);
    VLWfont f;
    CHECK(f.loadFont(&w1), "diff_wrapper_first");
    CHECK(f.loadFont(&w2), "diff_wrapper_second");
    CHECK(w1.close_calls == 1, "diff_wrapper_old_closed_once");
    CHECK(w2.close_calls == 0, "diff_wrapper_new_open");
    CHECK(f._fontLoaded && f._fontData == &w2 && f.gCount == 3, "diff_wrapper_state_valid");
  }

  // 6) failed reload leaves no stale state and closes both wrappers
  {
    CountingWrapper w1(valid);
    CountingWrapper w2(empty);
    VLWfont f;
    CHECK(f.loadFont(&w1), "failed_reload_first");
    CHECK(!f.loadFont(&w2), "failed_reload_second_false");
    check_reset(f, "failed_reload");
    CHECK(w1.close_calls == 1, "failed_reload_old_closed");
    CHECK(w2.close_calls == 1, "failed_reload_new_closed");
  }

  // 7) same-wrapper reload after seek(0) keeps the wrapper open
  {
    CountingWrapper w(valid);
    VLWfont f;
    CHECK(f.loadFont(&w), "same_wrapper_first");
    w.seek(0);
    CHECK(f.loadFont(&w), "same_wrapper_second");
    CHECK(w.close_calls == 0, "same_wrapper_kept_open");
    CHECK(f._fontLoaded && f._fontData == &w && f.gCount == 3 && f.gUnicode != nullptr, "same_wrapper_state_valid");
  }

  return g_failures - start_fail;
}

extern "C" void app_main(void)
{
  bool ok = display.init();
  printf("PR488 init=%d board=%u width=%d height=%d lgfx=%d.%d.%d\n",
         ok ? 1 : 0, (unsigned)display.getBoard(), (int)display.width(), (int)display.height(),
         LGFX_VERSION_MAJOR, LGFX_VERSION_MINOR, LGFX_VERSION_PATCH);
  std::fflush(stdout);
  display.setBrightness(255);
  display.setRotation(0);
  vTaskDelay(pdMS_TO_TICKS(200));

  uint32_t render_hash = 0;
  int f = run_vlw_tests(&render_hash);

  // Render with a freshly loaded VLW font on the real panel and capture the frame.
  ByteBuf valid = make_vlw(3);
  CountingWrapper w(valid);
  VLWfont vf;
  bool loaded = vf.loadFont(&w);
  display.setRotation(0);
  display.fillScreen(0x0000);
  int W = display.width(), H = display.height();
  display.fillRect(0, 0, W, 24, 0x001F);
  display.fillRect(0, H - 24, W, 24, 0x001F);
  if (loaded)
  {
    display.setFont(&vf);
    display.cp437(false);
    display.setTextColor(0xFFFF);
    display.setTextSize(4);
    display.drawChar(0x0041, 10, 40);
    display.drawChar(0x0043, 50, 40);
    display.drawChar(0x0045, 90, 40);
  }
  display.display();
  printf("PR488 PANEL width=%d height=%d loaded=%d render_hash=%08x\n",
         W, H, loaded ? 1 : 0, (unsigned)render_hash);
  std::fflush(stdout);
  vTaskDelay(pdMS_TO_TICKS(100));

  printf("PR488 SUMMARY fail=%d\n", f);
  printf("PR488 DONE\n");
  std::fflush(stdout);
  while (true) vTaskDelay(pdMS_TO_TICKS(1000));
}
