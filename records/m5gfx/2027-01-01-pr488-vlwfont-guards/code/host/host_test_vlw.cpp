// Host-level ASan/UBSan A/B harness for m5stack/M5GFX PR #488 (VLWfont).
#include <M5GFX.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdarg>
#include <vector>
#include <string>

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

#define CHECK(cond, name) do { \
  bool ok__ = (cond); \
  printf("PR488 CHECK %s %s\n", name, ok__ ? "PASS" : "FAIL"); \
  std::fflush(stdout); \
  if (!ok__) fail("check failed: %s", name); \
} while (0)

struct CountingWrapper : public DataWrapper
{
  std::vector<uint8_t> bytes;
  uint32_t pos = 0;
  int close_calls = 0;
  bool is_open = true;

  explicit CountingWrapper(std::vector<uint8_t> b) : bytes(std::move(b)) {}

  int read(uint8_t* buf, uint32_t len) override
  {
    if (!is_open) return 0;
    if (pos >= bytes.size()) return 0;
    uint32_t n = (uint32_t)bytes.size() - pos;
    if (n > len) n = len;
    memcpy(buf, &bytes[pos], n);
    pos += n;
    return (int)n;
  }
  void skip(int32_t offset) override { pos = (uint32_t)((int32_t)pos + offset); }
  bool seek(uint32_t offset) override { pos = offset; return is_open; }
  void close(void) override { ++close_calls; is_open = false; }
  int32_t tell(void) override { return (int32_t)pos; }
};

static void put32(std::vector<uint8_t>& v, uint32_t x)
{
  v.push_back((uint8_t)(x >> 24));
  v.push_back((uint8_t)(x >> 16));
  v.push_back((uint8_t)(x >> 8));
  v.push_back((uint8_t)(x));
}

// Build a tiny valid VLW font with sorted glyphs (0x41 A, 0x43 C, 0x45 E).
static std::vector<uint8_t> make_vlw(uint32_t glyph_count, bool truncate_last_header = false)
{
  struct G { uint16_t code; uint32_t h; uint32_t w; uint32_t adv; int32_t dy; int32_t dx; };
  const std::vector<G> glyphs = {
    {0x0041, 8, 8, 10, 8, 0},
    {0x0043, 8, 8, 10, 8, 0},
    {0x0045, 8, 8, 10, 8, 0},
  };
  std::vector<uint8_t> v;
  put32(v, glyph_count);   // gCount
  put32(v, 1);             // version
  put32(v, 12);            // yAdvance
  put32(v, 0);
  put32(v, 10);            // ascent
  put32(v, 2);             // descent
  uint32_t n = glyph_count;
  if (n > glyphs.size()) n = glyphs.size();
  for (uint32_t i = 0; i < n; ++i)
  {
    const G& g = glyphs[i];
    put32(v, g.code);      // [0] unicode
    put32(v, g.h);         // [1] height
    put32(v, g.w);         // [2] width
    put32(v, g.adv);       // [3] xAdvance
    put32(v, (uint32_t)g.dy); // [4] dY
    put32(v, (uint32_t)g.dx); // [5] dX
    put32(v, 0);           // [6] unused
    if (truncate_last_header && i + 1 == n && n == glyph_count)
    {
      // Only 4 of the 28 bytes of the last glyph header are present.
      v.resize(v.size() - 24);
      return v;
    }
  }
  for (uint32_t i = 0; i < n; ++i)
  {
    for (uint32_t y = 0; y < glyphs[i].h; ++y)
      for (uint32_t x = 0; x < glyphs[i].w; ++x)
        v.push_back((uint8_t)(((x + y + i) & 1) ? 0xFF : 0x40));
  }
  return v;
}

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
  CHECK(f.gCount == 0, (std::string(name) + "_gCount0").c_str());
  CHECK(f.yAdvance == 0 && f.spaceWidth == 0, (std::string(name) + "_metrics0").c_str());
  CHECK(f.ascent == 0 && f.descent == 0 && f.maxAscent == 0 && f.maxDescent == 0, (std::string(name) + "_ascent0").c_str());
  CHECK(f.gUnicode == nullptr && f.gWidth == nullptr && f.gxAdvance == nullptr && f.gdX == nullptr && f.gBitmap == nullptr, (std::string(name) + "_tables_null").c_str());
  CHECK(f._fontLoaded == false, (std::string(name) + "_fontLoaded_false").c_str());
  CHECK(f._fontData == nullptr, (std::string(name) + "_fontData_null").c_str());
}

static void test_default_lookup()
{
  VLWfont f;
  uint16_t idx = 0x1234;
  bool r = f.getUnicodeIndex(0x0041, &idx);
  CHECK(!r && idx == 0x1234, "default_lookup_false");
  CHECK(!f.getUnicodeIndex(0x0041, nullptr), "default_lookup_null_index");
  CHECK(!f.getUnicodeIndex(0x0000, &idx), "default_lookup_0");
}

static void test_lookup_loaded()
{
  CountingWrapper w(make_vlw(3));
  VLWfont f;
  bool ok = f.loadFont(&w);
  CHECK(ok && f._fontLoaded && f.gCount == 3, "load_valid");
  uint16_t idx = 0xBEEF;
  CHECK(f.getUnicodeIndex(0x0041, &idx) && idx == 0, "lookup_first");
  CHECK(f.getUnicodeIndex(0x0045, &idx) && idx == 2, "lookup_last");
  idx = 0xBEEF;
  CHECK(!f.getUnicodeIndex(0x0042, &idx) && idx == 0xBEEF, "lookup_gap_index_unchanged");
  idx = 0xBEEF;
  CHECK(!f.getUnicodeIndex(0x0046, &idx) && idx == 0xBEEF, "lookup_above_index_unchanged");
  idx = 0xBEEF;
  CHECK(!f.getUnicodeIndex(0x0020, &idx) && idx == 0xBEEF, "lookup_below_index_unchanged");
  CHECK(f.getUnicodeIndex(0x0043, nullptr), "lookup_found_null_index");
  FontMetrics m;
  f.getDefaultMetric(&m);
  CHECK(m.baseline == 10 && m.height == 12 && m.y_advance == 12, "default_metric_loaded");
}

static void test_zero_count()
{
  CountingWrapper w(make_vlw(0));
  VLWfont f;
  CHECK(!f.loadFont(&w), "zero_count_false");
  check_reset(f, "zero_count");
  CHECK(w.close_calls == 1, "zero_count_closed_once");
}

static void test_short_header()
{
  std::vector<uint8_t> shortbuf(10, 0);
  CountingWrapper w(shortbuf);
  VLWfont f;
  CHECK(!f.loadFont(&w), "short_header_false");
  check_reset(f, "short_header");
  CHECK(w.close_calls == 1, "short_header_closed_once");
}

static void test_truncated_glyph_table()
{
  CountingWrapper w(make_vlw(2, true));
  VLWfont f;
  CHECK(!f.loadFont(&w), "truncated_table_false");
  check_reset(f, "truncated_table");
  CHECK(w.close_calls == 1, "truncated_table_closed_once");
}

static void test_null_data()
{
  CountingWrapper w(make_vlw(3));
  VLWfont f;
  CHECK(f.loadFont(&w), "null_data_preload");
  CHECK(!f.loadFont(nullptr), "null_data_false");
  check_reset(f, "null_data");
  CHECK(w.close_calls == 1, "null_data_prev_closed_once");
}

static void test_same_wrapper_reload()
{
  CountingWrapper w(make_vlw(3));
  VLWfont f;
  CHECK(f.loadFont(&w), "same_wrapper_first");
  w.seek(0);
  CHECK(f.loadFont(&w), "same_wrapper_second_after_seek0");
  CHECK(w.close_calls == 0, "same_wrapper_not_closed");
  CHECK(f._fontLoaded && f._fontData == &w && f.gCount == 3 && f.gUnicode != nullptr, "same_wrapper_state_valid");
  uint16_t idx = 0;
  CHECK(f.getUnicodeIndex(0x0043, &idx) && idx == 1, "same_wrapper_lookup_after_reload");
}

static void test_same_wrapper_reload_no_seek()
{
  CountingWrapper w(make_vlw(3));
  VLWfont f;
  CHECK(f.loadFont(&w), "same_noseek_first");
  // Observe the behavior when the caller does not rewind the wrapper.
  bool second = f.loadFont(&w);
  printf("PR488 INFO same_wrapper_no_seek second=%d close_calls=%d fontLoaded=%d\n",
         (int)second, w.close_calls, (int)f._fontLoaded);
  std::fflush(stdout);
}

static void test_different_wrapper_reload()
{
  CountingWrapper w1(make_vlw(3));
  CountingWrapper w2(make_vlw(3));
  VLWfont f;
  CHECK(f.loadFont(&w1), "diff_wrapper_first");
  CHECK(f.loadFont(&w2), "diff_wrapper_second");
  CHECK(w1.close_calls == 1, "diff_wrapper_old_closed_once");
  CHECK(w2.close_calls == 0, "diff_wrapper_new_open");
  CHECK(f._fontLoaded && f._fontData == &w2 && f.gCount == 3, "diff_wrapper_state_valid");
}

static void test_failed_reload_resets()
{
  CountingWrapper w1(make_vlw(3));
  CountingWrapper w2(make_vlw(0));
  VLWfont f;
  CHECK(f.loadFont(&w1), "fail_reload_first");
  CHECK(!f.loadFont(&w2), "fail_reload_second_false");
  check_reset(f, "fail_reload");
  CHECK(w1.close_calls == 1, "fail_reload_old_closed");
  CHECK(w2.close_calls == 1, "fail_reload_new_closed");
}

static void test_eventual_fail_after_partial()
{
  // 3 glyph headers are present, then the bitmap area is cut short.
  // Header reads succeed; drawing a glyph later hits a short bitmap read,
  // which is pre-existing behavior, but load itself must still succeed here.
  std::vector<uint8_t> data = make_vlw(3);
  data.resize(24 + 3 * 28 + 1); // only 1 byte of bitmap
  CountingWrapper w(data);
  VLWfont f;
  bool ok = f.loadFont(&w);
  CHECK(ok, "short_bitmap_load_only_headers");
}

static void test_render()
{
  CountingWrapper w(make_vlw(3));
  VLWfont f;
  CHECK(f.loadFont(&w), "render_load");
  TestSprite s;
  if (!create_sprite(s)) { fail("createSprite failed"); return; }
  s.setFont(&f);
  s.cp437(false);
  s.drawChar(0x0041, 2, 2);
  s.drawChar(0x0043, 16, 2);
  s.drawChar(0x0045, 30, 2);
  uint32_t h = canvas_hash(s);
  printf("PR488 CHECK render_valid %s hash=%08x\n", h != 0 ? "PASS" : "FAIL", (unsigned)h);
  std::fflush(stdout);
  if (h == 0) fail("render hash zero");
  // Draw via LGFX_Sprite::loadFont(DataWrapper*) as the library entry point.
  CountingWrapper w2(make_vlw(3));
  TestSprite s2;
  if (!create_sprite(s2)) { fail("createSprite failed"); return; }
  CHECK(s2.loadFont(&w2), "sprite_loadfont");
  s2.cp437(false);
  s2.drawChar(0x0041, 2, 2);
  s2.drawChar(0x0043, 16, 2);
  s2.drawChar(0x0045, 30, 2);
  printf("PR488 CHECK render_sprite %s hash=%08x\n",
         canvas_hash(s2) == h ? "PASS" : "FAIL", (unsigned)canvas_hash(s2));
  std::fflush(stdout);
  if (canvas_hash(s2) != h) fail("sprite render hash differs from direct VLWfont render");
}

int main(int argc, char** argv)
{
  if (argc < 2)
  {
    printf("usage: %s <test>\n", argv[0]);
    return 2;
  }
  const char* t = argv[1];
  if (!strcmp(t, "default_lookup")) test_default_lookup();
  else if (!strcmp(t, "lookup_loaded")) test_lookup_loaded();
  else if (!strcmp(t, "zero_count")) test_zero_count();
  else if (!strcmp(t, "short_header")) test_short_header();
  else if (!strcmp(t, "truncated_glyph_table")) test_truncated_glyph_table();
  else if (!strcmp(t, "null_data")) test_null_data();
  else if (!strcmp(t, "same_wrapper_reload")) test_same_wrapper_reload();
  else if (!strcmp(t, "same_wrapper_reload_no_seek")) test_same_wrapper_reload_no_seek();
  else if (!strcmp(t, "different_wrapper_reload")) test_different_wrapper_reload();
  else if (!strcmp(t, "failed_reload_resets")) test_failed_reload_resets();
  else if (!strcmp(t, "short_bitmap_load")) test_eventual_fail_after_partial();
  else if (!strcmp(t, "render")) test_render();
  else { printf("unknown test %s\n", t); return 2; }
  printf("PR488 RESULT %s %s\n", t, g_failures ? "FAIL" : "PASS");
  return g_failures ? 1 : 0;
}
