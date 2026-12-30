// Host-level ASan A/B harness for m5stack/M5GFX PR #483 (font table bounds).
// Each test name is run in a separate process so a base-build ASan abort does
// not hide other results.
#include <M5GFX.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdarg>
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

struct TestSprite : public LGFX_Sprite {};

// Local custom tables so ASan can catch reads one element past the end.
static constexpr int CUSTOM_START = 32;
static constexpr int CUSTOM_END   = 200;
static constexpr int CUSTOM_COUNT = CUSTOM_END - CUSTOM_START + 1;
static uint8_t g_glcd_chartbl[CUSTOM_COUNT * 5];
static uint8_t g_fixed_chartbl[CUSTOM_COUNT * 16];
static const uint8_t g_glcd_info[]  = { CUSTOM_START, CUSTOM_END, 5 };
static const uint8_t g_fixed_info[] = { CUSTOM_START, CUSTOM_END, 0 };

static constexpr int BDF_COUNT = 3;
static uint8_t g_bdf_chartbl[BDF_COUNT * 16 * 2];
static const uint16_t g_bdf_index[BDF_COUNT] = { 0x41, 0x42, 0x43 };

static void init_custom_tables()
{
  for (int i = 0; i < CUSTOM_COUNT; ++i)
  {
    for (int b = 0; b < 5; ++b)
      g_glcd_chartbl[i * 5 + b] = (uint8_t)(((i + 1) * 7 + b * 31) & 0xFF);
    for (int y = 0; y < 16; ++y)
      g_glcd_chartbl[i * 5 + 0] |= 0;
    for (int b = 0; b < 16; ++b)
      g_fixed_chartbl[i * 16 + b] = (uint8_t)(((i + 3) * 13 + b * 17) & 0xFF);
  }
  for (int i = 0; i < BDF_COUNT; ++i)
    for (int y = 0; y < 16; ++y)
      for (int b = 0; b < 2; ++b)
        g_bdf_chartbl[(i * 16 + y) * 2 + b] = (uint8_t)(((i + 1) * 29 + y * 5 + b * 11) & 0xFF);
}

static bool create_sprite(TestSprite& s, int w = 64, int h = 64)
{
  s.setColorDepth(rgb565_2Byte);
  if (!s.createSprite(w, h)) return false;
  s.fillScreen(0);
  s.setTextColor(0xFFFFFF, 0x000000);
  s.setTextDatum(textdatum_t::top_left);
  return true;
}

static uint32_t px(LGFXBase& g, int x, int y)
{
  return g.readPixelRGB(x, y).get();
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

static uint32_t draw_one(const IFont* font, bool cp437, uint16_t c, int w = 64, int h = 64)
{
  TestSprite s;
  if (!create_sprite(s, w, h)) { fail("createSprite failed"); return 0; }
  s.setFont(font);
  s.cp437(cp437);
  s.drawChar(c, 4, 4);
  return canvas_hash(s);
}

static void expect_same(const char* name, uint32_t a, uint32_t b)
{
  printf("%s hashes a=%08x b=%08x %s\n", name, (unsigned)a, (unsigned)b, a == b ? "SAME" : "DIFF");
  if (a != b) fail("%s expected same hash", name);
}

// Font0 (GLCD, start=0 end=255): 0xFF without cp437 wraps to glyph 0.
static void test_font0_ff()
{
  uint32_t a = draw_one(&lgfx::fonts::Font0, false, 0x00FF);
  uint32_t b = draw_one(&lgfx::fonts::Font0, true,  0x0000);
  expect_same("font0_ff", a, b);
}

// Font0: 0xFE without cp437 still maps to the last glyph (0xFF with cp437).
static void test_font0_fe()
{
  uint32_t a = draw_one(&lgfx::fonts::Font0, false, 0x00FE);
  uint32_t b = draw_one(&lgfx::fonts::Font0, true,  0x00FF);
  expect_same("font0_fe", a, b);
}

// Font0: normal printable ASCII is unchanged.
static void test_font0_ascii()
{
  for (bool cp : {false, true})
  {
    TestSprite s;
    if (!create_sprite(s)) { fail("createSprite failed"); return; }
    s.setFont(&lgfx::fonts::Font0);
    s.cp437(cp);
    for (int c = 0x20; c <= 0x7E; ++c) s.drawChar((uint16_t)c, 4 + ((c - 0x20) % 8) * 7, 4 + ((c - 0x20) / 8) * 9);
    printf("font0_ascii cp437=%d hash=%08x\n", (int)cp, (unsigned)canvas_hash(s));
  }
}

// Custom GLCD font with end=200: c=200 must not increment past the table.
static void test_glcd_custom_end()
{
  GLCDfont custom(g_glcd_chartbl, g_glcd_info, 6, 8, 7);
  uint32_t dummy_false = draw_one(&custom, false, (uint16_t)CUSTOM_END);
  uint32_t dummy_true  = draw_one(&custom, true,  (uint16_t)(CUSTOM_END + 10));
  uint32_t real_true   = draw_one(&custom, true,  (uint16_t)CUSTOM_END);
  expect_same("glcd_custom_end", dummy_false, dummy_true);
  printf("glcd_custom_end real_true=%08x dummy=%08x %s\n",
         (unsigned)real_true, (unsigned)dummy_false, real_true != dummy_false ? "DIFF_OK" : "UNEXPECTED_SAME");
  if (real_true == dummy_false) fail("glcd_custom_end real glyph should differ from dummy");
}

// AsciiFont8x16 (FixedBMP, start=0 end=255): 0xFF without cp437 wraps to glyph 0.
static void test_ascii8x16_ff()
{
  uint32_t a = draw_one(&lgfx::fonts::AsciiFont8x16, false, 0x00FF);
  uint32_t b = draw_one(&lgfx::fonts::AsciiFont8x16, true,  0x0000);
  expect_same("ascii8x16_ff", a, b);
}

static void test_ascii8x16_fe()
{
  uint32_t a = draw_one(&lgfx::fonts::AsciiFont8x16, false, 0x00FE);
  uint32_t b = draw_one(&lgfx::fonts::AsciiFont8x16, true,  0x00FF);
  expect_same("ascii8x16_fe", a, b);
}

// Custom FixedBMP font with end=200: c=200 must not increment past the table.
static void test_fixed_custom_end()
{
  FixedBMPfont custom(g_fixed_chartbl, g_fixed_info, 8, 16, 13);
  uint32_t dummy_false = draw_one(&custom, false, (uint16_t)CUSTOM_END);
  uint32_t dummy_true  = draw_one(&custom, true,  (uint16_t)(CUSTOM_END + 10));
  uint32_t real_true   = draw_one(&custom, true,  (uint16_t)CUSTOM_END);
  expect_same("fixed_custom_end", dummy_false, dummy_true);
  printf("fixed_custom_end real_true=%08x dummy=%08x %s\n",
         (unsigned)real_true, (unsigned)dummy_false, real_true != dummy_false ? "DIFF_OK" : "UNEXPECTED_SAME");
  if (real_true == dummy_false) fail("fixed_custom_end real glyph should differ from dummy");
}

// BDFfont: character larger than every index entry must not dereference end.
static void test_bdf_oob()
{
  BDFfont custom(g_bdf_chartbl, g_bdf_index, BDF_COUNT, 16, 8, 16, 14, 16);
  uint32_t a = draw_one(&custom, false, 0x1234);
  uint32_t b = draw_one(&custom, false, 0x1222);
  expect_same("bdf_oob", a, b);
}

// BDFfont: last entry and present entries render normally.
static void test_bdf_valid()
{
  BDFfont custom(g_bdf_chartbl, g_bdf_index, BDF_COUNT, 16, 8, 16, 14, 16);
  TestSprite s;
  if (!create_sprite(s)) { fail("createSprite failed"); return; }
  s.setFont(&custom);
  s.drawChar(0x0041, 4, 4);
  s.drawChar(0x0042, 24, 4);
  s.drawChar(0x0043, 44, 4);
  printf("bdf_valid hash=%08x\n", (unsigned)canvas_hash(s));
}


// Classic charset shift (c >= 176 without cp437 -> c+1) still matches for in-range chars.
static void test_shift_mapping()
{
  uint32_t blank = draw_one(&lgfx::fonts::Font0, true, 0x0020);
  uint32_t a = draw_one(&lgfx::fonts::Font0, false, 0x00B0);
  uint32_t b = draw_one(&lgfx::fonts::Font0, true,  0x00B1);
  expect_same("font0_shift", a, b);
  printf("font0_shift blank=%08x a=%08x %s\n", (unsigned)blank, (unsigned)a, a != blank ? "NONBLANK" : "BLANK");
  if (a == blank) fail("font0_shift glyph should be non-blank");

  uint32_t b2 = draw_one(&lgfx::fonts::AsciiFont8x16, true, 0x0020);
  uint32_t c = draw_one(&lgfx::fonts::AsciiFont8x16, false, 0x00B0);
  uint32_t d = draw_one(&lgfx::fonts::AsciiFont8x16, true,  0x00B1);
  expect_same("ascii8x16_shift", c, d);
  printf("ascii8x16_shift blank=%08x c=%08x %s\n", (unsigned)b2, (unsigned)c, c != b2 ? "NONBLANK" : "BLANK");
  if (c == b2) fail("ascii8x16_shift glyph should be non-blank");
}

// Normal glyph rendering across fonts must stay identical between base/head.
static void test_normal_mix()
{
  TestSprite s;
  if (!create_sprite(s, 128, 64)) { fail("createSprite failed"); return; }
  s.setFont(&lgfx::fonts::Font0);
  s.cp437(false);
  int x = 2;
  for (int c : {0x41, 0x52, 0x67, 0xA0, 0xAF, 0xC0, 0xFE})
  {
    s.drawChar((uint16_t)c, x, 2);
    x += 8;
  }
  s.setFont(&lgfx::fonts::AsciiFont8x16);
  s.cp437(false);
  x = 2;
  for (int c : {0x41, 0x52, 0x67, 0xA0, 0xAF, 0xC0, 0xFE})
  {
    s.drawChar((uint16_t)c, x, 20);
    x += 10;
  }
  printf("normal_mix hash=%08x\n", (unsigned)canvas_hash(s));
}

int main(int argc, char** argv)
{
  if (argc < 2) { printf("usage: test <name>\n"); return 2; }
  init_custom_tables();
  std::string name = argv[1];
  if (name == "font0_ff") test_font0_ff();
  else if (name == "font0_fe") test_font0_fe();
  else if (name == "font0_ascii") test_font0_ascii();
  else if (name == "glcd_custom_end") test_glcd_custom_end();
  else if (name == "ascii8x16_ff") test_ascii8x16_ff();
  else if (name == "ascii8x16_fe") test_ascii8x16_fe();
  else if (name == "fixed_custom_end") test_fixed_custom_end();
  else if (name == "bdf_oob") test_bdf_oob();
  else if (name == "bdf_valid") test_bdf_valid();
  else if (name == "shift_mapping") test_shift_mapping();
  else if (name == "normal_mix") test_normal_mix();
  else { printf("unknown test %s\n", name.c_str()); return 2; }
  printf("%s %s failures=%d\n", name.c_str(), g_failures ? "FAIL" : "PASS", g_failures);
  return g_failures ? 1 : 0;
}
