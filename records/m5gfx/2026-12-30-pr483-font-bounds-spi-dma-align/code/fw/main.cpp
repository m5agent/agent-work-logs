#include <M5GFX.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdarg>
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

static bool same_hash(const char* name, uint32_t a, uint32_t b)
{
  bool ok = (a == b);
  printf("PR483 CHECK %s %s a=%08x b=%08x\n", name, ok ? "PASS" : "FAIL", (unsigned)a, (unsigned)b);
  std::fflush(stdout);
  if (!ok) fail("%s hashes differ", name);
  return ok;
}

static int run_font_tests()
{
  int start_fail = g_failures;

  // Font0 (GLCD, start=0 end=255): without cp437 0xFF wraps to glyph 0.
  {
    uint32_t a = draw_one(&lgfx::fonts::Font0, false, 0x00FF);
    uint32_t b = draw_one(&lgfx::fonts::Font0, true,  0x0000);
    same_hash("font0_ff", a, b);
  }
  // Classic charset shift still maps 0xB0 -> 0xB1 for in-range glyphs.
  {
    uint32_t blank = draw_one(&lgfx::fonts::Font0, true, 0x0020);
    uint32_t a = draw_one(&lgfx::fonts::Font0, false, 0x00B0);
    uint32_t b = draw_one(&lgfx::fonts::Font0, true,  0x00B1);
    same_hash("font0_shift", a, b);
    if (a == blank) fail("font0_shift glyph is blank");
  }
  // Custom GLCD font with end=200: 200 must not increment past the table.
  {
    GLCDfont custom(g_glcd_chartbl, g_glcd_info, 6, 8, 7);
    uint32_t dummy_false = draw_one(&custom, false, (uint16_t)CUSTOM_END);
    uint32_t dummy_true  = draw_one(&custom, true,  (uint16_t)(CUSTOM_END + 10));
    uint32_t real_true   = draw_one(&custom, true,  (uint16_t)CUSTOM_END);
    same_hash("glcd_custom_end_dummy", dummy_false, dummy_true);
    bool diff = (real_true != dummy_false);
    printf("PR483 CHECK glcd_custom_end_real %s real=%08x dummy=%08x\n",
           diff ? "PASS" : "FAIL", (unsigned)real_true, (unsigned)dummy_false);
    std::fflush(stdout);
    if (!diff) fail("glcd_custom_end real glyph equals dummy");
  }
  // AsciiFont8x16 (FixedBMP, start=0 end=255): without cp437 0xFF wraps to glyph 0.
  {
    uint32_t a = draw_one(&lgfx::fonts::AsciiFont8x16, false, 0x00FF);
    uint32_t b = draw_one(&lgfx::fonts::AsciiFont8x16, true,  0x0000);
    same_hash("ascii8x16_ff", a, b);
  }
  {
    uint32_t blank = draw_one(&lgfx::fonts::AsciiFont8x16, true, 0x0020);
    uint32_t a = draw_one(&lgfx::fonts::AsciiFont8x16, false, 0x00B0);
    uint32_t b = draw_one(&lgfx::fonts::AsciiFont8x16, true,  0x00B1);
    same_hash("ascii8x16_shift", a, b);
    if (a == blank) fail("ascii8x16_shift glyph is blank");
  }
  // Custom FixedBMP font with end=200: 200 must not increment past the table.
  {
    FixedBMPfont custom(g_fixed_chartbl, g_fixed_info, 8, 16, 13);
    uint32_t dummy_false = draw_one(&custom, false, (uint16_t)CUSTOM_END);
    uint32_t dummy_true  = draw_one(&custom, true,  (uint16_t)(CUSTOM_END + 10));
    uint32_t real_true   = draw_one(&custom, true,  (uint16_t)CUSTOM_END);
    same_hash("fixed_custom_end_dummy", dummy_false, dummy_true);
    bool diff = (real_true != dummy_false);
    printf("PR483 CHECK fixed_custom_end_real %s real=%08x dummy=%08x\n",
           diff ? "PASS" : "FAIL", (unsigned)real_true, (unsigned)dummy_false);
    std::fflush(stdout);
    if (!diff) fail("fixed_custom_end real glyph equals dummy");
  }
  // BDFfont: character larger than every index entry must not match a glyph.
  {
    BDFfont custom(g_bdf_chartbl, g_bdf_index, BDF_COUNT, 16, 8, 16, 14, 16);
    uint32_t a = draw_one(&custom, false, 0x1234);
    uint32_t b = draw_one(&custom, false, 0x1222);
    same_hash("bdf_oob_dummy", a, b);
    TestSprite s;
    if (!create_sprite(s)) fail("createSprite failed");
    else
    {
      s.setFont(&custom);
      s.drawChar(0x0041, 4, 4);
      s.drawChar(0x0042, 24, 4);
      s.drawChar(0x0043, 44, 4);
      uint32_t h = canvas_hash(s);
      printf("PR483 CHECK bdf_valid %s hash=%08x\n", (h != a) ? "PASS" : "FAIL", (unsigned)h);
      std::fflush(stdout);
      if (h == a) fail("bdf_valid matches dummy");
    }
  }
  // Normal mixed glyph rendering digest for base/head comparison.
  {
    TestSprite s;
    if (!create_sprite(s, 128, 64)) fail("createSprite failed");
    else
    {
      s.setFont(&lgfx::fonts::Font0);
      s.cp437(false);
      int x = 2;
      for (int c : {0x41, 0x52, 0x67, 0xA0, 0xB0, 0xC0, 0xFE})
      {
        s.drawChar((uint16_t)c, x, 2);
        x += 8;
      }
      s.setFont(&lgfx::fonts::AsciiFont8x16);
      s.cp437(false);
      x = 2;
      for (int c : {0x41, 0x52, 0x67, 0xA0, 0xB0, 0xC0, 0xFE})
      {
        s.drawChar((uint16_t)c, x, 20);
        x += 10;
      }
      printf("PR483 CHECK normal_mix INFO hash=%08x\n", (unsigned)canvas_hash(s));
      std::fflush(stdout);
    }
  }
  return g_failures - start_fail;
}

extern "C" void app_main(void)
{
  init_custom_tables();
  bool ok = display.init();
  printf("PR483 init=%d board=%u width=%d height=%d lgfx=%d.%d.%d\n",
         ok ? 1 : 0, (unsigned)display.getBoard(), (int)display.width(), (int)display.height(),
         LGFX_VERSION_MAJOR, LGFX_VERSION_MINOR, LGFX_VERSION_PATCH);
  std::fflush(stdout);
  display.setBrightness(255);
  display.setRotation(0);
  vTaskDelay(pdMS_TO_TICKS(200));

  int f = run_font_tests();

  // Exercise Bus_SPI DMA allocation paths with real display transfers:
  // full-screen 16-bit fill (>32KB, SCT path on S3) and sub-32KB fills (dmadesc path).
  display.startWrite();
  display.fillScreen(0x001F);
  display.fillRect(10, 10, 100, 100, 0xF800);
  display.fillRect(20, 120, 90, 40, 0x07E0);
  display.endWrite();
  display.setTextColor(0xFFFF);
  display.setCursor(4, 180);
  display.setTextSize(1);
  display.setFont(&lgfx::fonts::Font0);
  display.cp437(false);
  display.print("PR483 font+dma");
  display.display();
  printf("PR483 SPI_DMA_FILL PASS width=%d height=%d\n", (int)display.width(), (int)display.height());
  std::fflush(stdout);

  // Final frame: one bar per font check group (green = all font checks passed).
  display.setRotation(0);
  display.fillScreen(0);
  int w = display.width(), h = display.height();
  uint32_t color = f ? 0xFF0000u : 0x00FF00u;
  display.fillRect(8, h / 3, w - 16, h / 3, color);
  display.fillRect(8, 8, w - 16, 24, color);
  display.display();

  printf("PR483 SUMMARY fail=%d\n", f);
  printf("PR483 DONE\n");
  std::fflush(stdout);
  while (true) vTaskDelay(pdMS_TO_TICKS(1000));
}
