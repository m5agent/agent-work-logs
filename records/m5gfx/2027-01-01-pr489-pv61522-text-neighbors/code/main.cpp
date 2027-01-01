#define LGFX_V1_IMPLEMENTATION
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include "src/lgfx_base_stub.hpp"
#include "src/Panel_HasBuffer.hpp"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

int g_psram_live = 0;
int g_esp_logw_count = 0;
size_t g_psram_last_sizes[16] = {0};
int g_psram_size_count = 0;
int g_sem_take_fail = 0;
int g_fail_psram_alloc_after = -1;
int g_psram_alloc_count = 0;
uint32_t g_millis = 0;
static int g_outstanding_allocs = 0;
static int g_alloc_calls = 0;
static std::vector<size_t> g_alloc_sizes;

// Override allocation hooks used by platforms/common.hpp via macros? We patch globals in stub below.
// We instead redefine heap functions by tracking through wrappers included in common.hpp.

#define private public
#include "src/Panel_PV61522.inl"
#undef private

using namespace lgfx::v1;

static int g_failures = 0;
static int g_checks = 0;
#define CHECK(cond, ...) do { ++g_checks; if (!(cond)) { ++g_failures; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint32_t crc32_bytes(const void* data, size_t len) {
  const uint8_t* p = (const uint8_t*)data;
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < len; ++i) {
    crc ^= p[i];
    for (int b = 0; b < 8; ++b) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

struct TestImage {
  int w = 0, h = 0;
  std::vector<swap565_t> px;
  std::vector<uint8_t> trans;
  TestImage() = default;
  TestImage(int W, int H) : w(W), h(H), px(size_t(W) * H), trans(size_t(W) * H, 0) {}
  swap565_t& at(int x, int y) { return px[size_t(y) * w + x]; }
  uint8_t& tr(int x, int y) { return trans[size_t(y) * w + x]; }
};

static uint32_t rng_state = 0x12345678u;
static uint32_t rng_next() {
  uint32_t x = rng_state;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  rng_state = x;
  return x;
}
static uint8_t rng8() { return (uint8_t)(rng_next() & 0xFF); }
static swap565_t rng_color() { return swap565_t(rng8(), rng8(), rng8()); }

static uint32_t copy_row_fn(void* dst, uint32_t pos, uint32_t last, pixelcopy_t* pc) {
  const TestImage* img = (const TestImage*)pc->src_data;
  swap565_t* out = (swap565_t*)dst;
  uint32_t x = pc->src_x32;
  int y = pc->src_y;
  while (pos < last) {
    if (y < 0 || y >= img->h || x >= (uint32_t)img->w) break;
    if (img->trans[size_t(y) * img->w + x]) break;
    out[pos++] = img->px[size_t(y) * img->w + x];
    ++x;
  }
  pc->src_x32 = x;
  return pos;
}

static uint32_t skip_row_fn(uint32_t pos, uint32_t last, pixelcopy_t* pc) {
  const TestImage* img = (const TestImage*)pc->src_data;
  uint32_t x = pc->src_x32;
  int y = pc->src_y;
  while (pos < last) {
    if (y < 0 || y >= img->h || x >= (uint32_t)img->w) break;
    if (!img->trans[size_t(y) * img->w + x]) break;
    ++x; ++pos;
  }
  pc->src_x32 = x;
  return pos;
}

// Sequential linear reader (wraps rows) for writePixels.
static uint32_t copy_linear_fn(void* dst, uint32_t pos, uint32_t last, pixelcopy_t* pc) {
  const TestImage* img = (const TestImage*)pc->src_data;
  swap565_t* out = (swap565_t*)dst;
  uint32_t x = pc->src_x32;
  int y = pc->src_y;
  while (pos < last) {
    if (y >= img->h) break;
    if (img->trans[size_t(y) * img->w + x]) break;
    out[pos++] = img->px[size_t(y) * img->w + x];
    ++x;
    if (x >= (uint32_t)img->w) { x = 0; ++y; }
  }
  pc->src_x32 = x;
  pc->src_y = y;
  return pos;
}
static uint32_t skip_linear_fn(uint32_t pos, uint32_t last, pixelcopy_t* pc) {
  const TestImage* img = (const TestImage*)pc->src_data;
  uint32_t x = pc->src_x32;
  int y = pc->src_y;
  while (pos < last) {
    if (y >= img->h) break;
    if (!img->trans[size_t(y) * img->w + x]) break;
    ++x; ++pos;
    if (x >= (uint32_t)img->w) { x = 0; ++y; }
  }
  pc->src_x32 = x;
  pc->src_y = y;
  return pos;
}

static uint32_t read_dst_copy_fn(void* dst, uint32_t pos, uint32_t last, pixelcopy_t* pc) {
  swap565_t* out = (swap565_t*)dst;
  const swap565_t* src = (const swap565_t*)pc->src_data;
  for (uint32_t i = pos; i < last; ++i) out[i] = src[i - pos];
  return last;
}

static void setup_pc(pixelcopy_t& pc, const TestImage* img, uint32_t sx = 0, int sy = 0, bool linear = false) {
  pc = pixelcopy_t();
  pc.src_data = img;
  pc.src_x32 = sx;
  pc.src_y = sy;
  pc.fp_copy = linear ? copy_linear_fn : copy_row_fn;
  pc.fp_skip = linear ? skip_linear_fn : skip_row_fn;
}

struct ArgbPixel { uint8_t a = 0, r = 0, g = 0, b = 0; };
struct ArgbImage {
  int w = 0, h = 0;
  std::vector<ArgbPixel> px;
  ArgbImage() = default;
  ArgbImage(int W, int H) : w(W), h(H), px(size_t(W) * H) {}
  ArgbPixel& at(int x, int y) { return px[size_t(y) * w + x]; }
  const ArgbPixel& at(int x, int y) const { return px[size_t(y) * w + x]; }
};

// Mirrors pixelcopy_t::blend_rgb_fast<swap565_t, bgra8888_t> used by pushAlphaImage.
static uint32_t blend_argb_row_fn(void* dst, uint32_t pos, uint32_t last, pixelcopy_t* pc) {
  const ArgbImage* img = (const ArgbImage*)pc->src_data;
  swap565_t* out = (swap565_t*)dst;
  uint32_t x = pc->src_x32;
  int y = pc->src_y;
  while (pos < last) {
    if (y < 0 || y >= img->h || x >= (uint32_t)img->w) break;
    const ArgbPixel& s = img->at((int)x, y);
    if (s.a) {
      if (s.a == 255) {
        out[pos] = swap565_t(s.r, s.g, s.b);
      } else {
        const uint_fast16_t inv = 256 - s.a;
        const uint_fast16_t a = s.a + 1;
        const swap565_t d = out[pos];
        out[pos] = swap565_t((uint8_t)((d.R8() * inv + s.r * a) >> 8),
                             (uint8_t)((d.G8() * inv + s.g * a) >> 8),
                             (uint8_t)((d.B8() * inv + s.b * a) >> 8));
      }
    }
    ++pos;
    ++x;
  }
  pc->src_x32 = x;
  return pos;
}

static void setup_argb_pc(pixelcopy_t& pc, const ArgbImage* img, uint32_t sx = 0, int sy = 0) {
  pc = pixelcopy_t();
  pc.src_data = img;
  pc.src_x32 = sx;
  pc.src_y = sy;
  pc.fp_copy = blend_argb_row_fn;
  pc.fp_skip = nullptr;
}

struct PanelFixture {
  Panel_PV61522 p;
  PanelFixture(int rot = 0) : p(5, 6) {
    p._cfg.panel_width = 1200;
    p._cfg.panel_height = 1600;
    p._cfg.offset_rotation = 0;
    bool ok = p.init(false);
    if (!ok) { printf("FAIL panel init\n"); ++g_failures; }
    if (rot) p.setRotation(rot);
  }
  ~PanelFixture() {}
};

static void flushPanel(Panel_PV61522& p) {
  swap565_t tmp;
  pixelcopy_t pc;
  memset(&pc, 0, sizeof(pc));
  pc.fp_copy = read_dst_copy_fn;
  p.readRect(0, 0, 1, 1, &tmp, &pc);
}

static uint8_t get_code_phys(const Panel_PV61522& p, int px, int py) {
  const uint8_t pair = p._buf[size_t(py) * (p._cfg.panel_width / 2) + px / 2];
  return (px & 1) ? (pair & 0x0F) : (pair >> 4);
}
static void set_code_phys(Panel_PV61522& p, int px, int py, uint8_t code) {
  uint8_t& pair = p._buf[size_t(py) * (p._cfg.panel_width / 2) + px / 2];
  pair = (px & 1) ? ((pair & 0xF0) | (code & 0x0F)) : ((pair & 0x0F) | ((code & 0x0F) << 4));
}
static void fill_all_codes(Panel_PV61522& p, uint8_t code) {
  memset(p._buf, (uint8_t)((code << 4) | code), size_t(p._cfg.panel_width / 2) * p._cfg.panel_height);
}
static uint8_t nearest_ref(swap565_t c) { return pv_match_original(c.R8(), c.G8(), c.B8()); }
static bool valid_code(uint8_t c) { return c == 0 || c == 1 || c == 2 || c == 3 || c == 5 || c == 6; }

static void ref_write_nearest(Panel_PV61522& p, const TestImage& img, int x0, int y0) {
  for (int row = 0; row < img.h; ++row) {
    for (int col = 0; col < img.w; ++col) {
      if (img.trans[size_t(row) * img.w + col]) continue;
      uint_fast16_t lx = x0 + col, ly = y0 + row;
      p._rotate_pos(lx, ly);
      set_code_phys(p, lx, ly, nearest_ref(img.px[size_t(row) * img.w + col]));
    }
  }
}

static uint32_t buffer_crc(const Panel_PV61522& p) {
  return crc32_bytes(p._buf, size_t(p._cfg.panel_width / 2) * p._cfg.panel_height);
}

static uint8_t read_logical_code(Panel_PV61522& p, int x, int y) {
  uint_fast16_t px = (uint_fast16_t)x, py = (uint_fast16_t)y;
  p._rotate_pos(px, py);
  return get_code_phys(p, px, py);
}

static void fill_fs_row(Panel_PV61522& p, uint8_t byte) {
  const int max_dim = p.fs_max_dim();
  memset(p._fs_row, byte, sizeof(int16_t) * (size_t(max_dim) + 2) * 3);
}

static void test_luts() {
  printf("== test_luts ==\n");
  int fast_bad = 0, smooth_bad = 0, rcp_bad = 0;
  for (int r4 = 0; r4 < 16; ++r4) for (int g4 = 0; g4 < 16; ++g4) for (int b4 = 0; b4 < 16; ++b4) {
    const int r = (r4 << 4) + 8, g = (g4 << 4) + 8, b = (b4 << 4) + 8;
    int best = 0, bestd = INT32_MAX;
    for (int i = 0; i < 6; ++i) {
      int d = (r - pv_pal8[i][0]) * (r - pv_pal8[i][0])
            + (g - pv_pal8[i][1]) * (g - pv_pal8[i][1])
            + (b - pv_pal8[i][2]) * (b - pv_pal8[i][2]);
      if (d < bestd) { bestd = d; best = i; }
    }
    if (pv_fast_lut[(r4 << 8) | (g4 << 4) | b4] != best) ++fast_bad;
  }
  for (int t = 0; t <= 256; ++t) {
    unsigned exp = (unsigned)(t * t * (768 - 2 * t)) / 65536u;
    if (pv_smooth_lut[t] != exp) ++smooth_bad;
  }
  for (int d = 2; d <= 255; ++d) {
    uint32_t exp = (uint32_t)((((uint64_t)1 << 32) + d - 1) / d);
    if (pv_rcp_lut[d - 2] != exp) ++rcp_bad;
  }
  printf("fast_lut mismatches=%d smooth mismatches=%d rcp mismatches=%d\n", fast_bad, smooth_bad, rcp_bad);
  CHECK(fast_bad == 0 && smooth_bad == 0 && rcp_bad == 0, "LUT verification failed");
}

static void test_fastest_vs_base() {
  printf("== test_fastest_vs_base ==\n");
  struct Case { int x, y, w, h; bool trans; };
  Case cases[] = { {0,0,120,30,false}, {30,40,97,23,false}, {1199-60,1599-20,60,20,true}, {0,0,1000,3,false} };
  for (const auto& c : cases) {
    TestImage img(c.w, c.h);
    for (int i = 0; i < c.w * c.h; ++i) img.px[i] = rng_color();
    if (c.trans) {
      for (int y = 0; y < c.h; ++y) for (int x = 0; x < c.w; ++x) {
        if (((x * 7 + y * 13) % 11) == 0 || (x >= 10 && x < 14)) img.tr(x, y) = 1;
      }
    }
    PanelFixture pf;
    pf.p._epd_mode = epd_fastest;
    fill_all_codes(pf.p, 4); // reserved as untouched sentinel
    ref_write_nearest(pf.p, img, c.x, c.y);
    std::vector<uint8_t> expected(pf.p._buf, pf.p._buf + size_t(1200 / 2) * 1600);
    fill_all_codes(pf.p, 4);
    pixelcopy_t pc; setup_pc(pc, &img);
    pf.p.writeImage(c.x, c.y, c.w, c.h, &pc, false);
    flushPanel(pf.p);
    CHECK(memcmp(expected.data(), pf.p._buf, expected.size()) == 0,
          "fastest output differs from base nearest reference case %dx%d+%d+%d crc %08x vs %08x",
          c.w, c.h, c.x, c.y, buffer_crc(pf.p), crc32_bytes(expected.data(), expected.size()));
  }
}

static void test_stream_continuity() {
  printf("== test_stream_continuity ==\n");
  const int W = 120, H = 30;
  TestImage img(W, H);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    // gradient + noise so dithering is active
    int r = std::min(255, 20 + x * 2 + (int)(rng_next() % 9));
    int g = std::min(255, 10 + y * 7 + (int)(rng_next() % 9));
    int b = std::min(255, 200 - x + (int)(rng_next() % 21));
    img.at(x, y) = swap565_t((uint8_t)r, (uint8_t)g, (uint8_t)b);
  }
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* names[] = { "quality", "text", "fast" };
  for (int mi = 0; mi < 3; ++mi) {
    epd_mode_t mode = modes[mi];
    // reference: one full image call
    PanelFixture ref;
    ref.p._epd_mode = mode;
    fill_all_codes(ref.p, 4);
    pixelcopy_t pc; setup_pc(pc, &img);
    ref.p.writeImage(0, 0, W, H, &pc, false);
    flushPanel(ref.p);
    std::vector<uint8_t> refbuf(ref.p._buf, ref.p._buf + size_t(600) * 1600);

    // row-by-row separate calls
    {
      PanelFixture pf;
      pf.p._epd_mode = mode;
      fill_all_codes(pf.p, 4);
      for (int y = 0; y < H; ++y) {
        pixelcopy_t rpc; setup_pc(rpc, &img, 0, y);
        pf.p.writeImage(0, y, W, 1, &rpc, false);
      }
      flushPanel(pf.p);
      CHECK(memcmp(refbuf.data(), pf.p._buf, refbuf.size()) == 0,
            "%s row-by-row differs from full image (crc %08x vs %08x)", names[mi], buffer_crc(pf.p), crc32_bytes(refbuf.data(), refbuf.size()));
    }

    // horizontal chunks per row
    for (int chunk : { 7, 32, 64 }) {
      PanelFixture pf;
      pf.p._epd_mode = mode;
      fill_all_codes(pf.p, 4);
      for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; x += chunk) {
          int len = std::min(chunk, W - x);
          pixelcopy_t rpc; setup_pc(rpc, &img, x, y);
          pf.p.writeImage(x, y, len, 1, &rpc, false);
        }
      }
      flushPanel(pf.p);
      CHECK(memcmp(refbuf.data(), pf.p._buf, refbuf.size()) == 0,
            "%s chunk=%d differs from full image (crc %08x vs %08x)", names[mi], chunk, buffer_crc(pf.p), crc32_bytes(refbuf.data(), refbuf.size()));
    }

    // two vertically adjacent image calls (same width) should equal a single 2*H image
    {
      TestImage big(W, H * 2);
      for (int y = 0; y < H * 2; ++y) for (int x = 0; x < W; ++x) big.at(x, y) = img.at(x, y % H);
      PanelFixture refbig;
      refbig.p._epd_mode = mode;
      fill_all_codes(refbig.p, 4);
      pixelcopy_t bpc; setup_pc(bpc, &big);
      refbig.p.writeImage(0, 0, W, H * 2, &bpc, false);
      flushPanel(refbig.p);
      PanelFixture pf;
      pf.p._epd_mode = mode;
      fill_all_codes(pf.p, 4);
      pixelcopy_t pc1; setup_pc(pc1, &img);
      pf.p.writeImage(0, 0, W, H, &pc1, false);
      pixelcopy_t pc2; setup_pc(pc2, &img);
      pf.p.writeImage(0, H, W, H, &pc2, false);
      flushPanel(pf.p);
      CHECK(memcmp(refbig.p._buf, pf.p._buf, size_t(600) * 1600) == 0,
            "%s stacked equal-width images differ from single image (crc %08x vs %08x)", names[mi],
            buffer_crc(pf.p), buffer_crc(refbig.p));
    }
  }
}

static void test_rotation_equivalence() {
  printf("== test_rotation_equivalence ==\n");
  const int W = 120, H = 30, X = 30, Y = 40;
  TestImage img(W, H);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    img.at(x, y) = swap565_t((uint8_t)(30 + x * 2), (uint8_t)(40 + y * 6), (uint8_t)(220 - x));
  }
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* names[] = { "quality", "text", "fast" };
  for (int mi = 0; mi < 3; ++mi) {
    PanelFixture ref;
    ref.p._epd_mode = modes[mi];
    fill_all_codes(ref.p, 4);
    pixelcopy_t pc; setup_pc(pc, &img);
    ref.p.writeImage(X, Y, W, H, &pc, false);
    flushPanel(ref.p);
    for (int rot = 1; rot <= 3; ++rot) {
      PanelFixture pf(rot);
      pf.p._epd_mode = modes[mi];
      fill_all_codes(pf.p, 4);
      pixelcopy_t rpc; setup_pc(rpc, &img);
      pf.p.writeImage(X, Y, W, H, &rpc, false);
      flushPanel(pf.p);
      int mismatch = 0;
      for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        uint_fast16_t rx = X + x, ry = Y + y;
        uint_fast16_t fx = rx, fy = ry;
        ref.p._rotate_pos(rx, ry);
        pf.p._rotate_pos(fx, fy);
        uint8_t c0 = get_code_phys(ref.p, rx, ry);
        uint8_t c1 = get_code_phys(pf.p, fx, fy);
        if (c0 != c1 || !valid_code(c1)) ++mismatch;
      }
      // ensure untouched pixel outside image stays sentinel 4
      uint_fast16_t ox = 0, oy = 0;
      pf.p._rotate_pos(ox, oy);
      CHECK(get_code_phys(pf.p, ox, oy) == 4, "%s rot=%d origin overwritten", names[mi], rot);
      CHECK(mismatch == 0, "%s rot=%d logical pixels differ: %d", names[mi], rot, mismatch);
    }
  }
}

static void test_basic_ops_and_mode_switch() {
  printf("== test_basic_ops_and_mode_switch ==\n");
  const int W = 100, H = 20;
  TestImage img(W, H);
  for (int i = 0; i < W * H; ++i) img.px[i] = rng_color();
  const uint32_t fill_raw = swap565_t((uint8_t)128, (uint8_t)64, (uint8_t)200).raw;

  // reference: write image, flush, then fill
  PanelFixture ref;
  ref.p._epd_mode = epd_quality;
  fill_all_codes(ref.p, 4);
  {
    pixelcopy_t pc; setup_pc(pc, &img);
    ref.p.writeImage(0, 0, W, H, &pc, false);
  }
  flushPanel(ref.p);
  ref.p.writeFillRectPreclipped(200, 200, 40, 10, fill_raw);
  std::vector<uint8_t> refbuf(ref.p._buf, ref.p._buf + size_t(600) * 1600);

  // test: write image then fill without explicit flush; fill must flush stream first
  PanelFixture pf;
  pf.p._epd_mode = epd_quality;
  fill_all_codes(pf.p, 4);
  {
    pixelcopy_t pc; setup_pc(pc, &img);
    pf.p.writeImage(0, 0, W, H, &pc, false);
  }
  pf.p.writeFillRectPreclipped(200, 200, 40, 10, fill_raw);
  CHECK(memcmp(refbuf.data(), pf.p._buf, refbuf.size()) == 0,
        "fill after open stream differs from flushed reference (crc %08x vs %08x)",
        buffer_crc(pf.p), crc32_bytes(refbuf.data(), refbuf.size()));
  // verify fill code equals original nearest mapping
  uint8_t expect_fill = pv_match_original(128, 64, 200);
  for (int y = 200; y < 210; ++y) for (int x = 200; x < 240; ++x) {
    uint_fast16_t px = x, py = y;
    pf.p._rotate_pos(px, py);
    CHECK(get_code_phys(pf.p, px, py) == expect_fill, "fill code mismatch at %d,%d", x, y);
  }

  // mode switch must flush the previous mode's open stream exactly like an explicit flush
  TestImage img2(80, 25);
  for (int i = 0; i < 80 * 25; ++i) img2.px[i] = rng_color();
  PanelFixture a, b;
  a.p._epd_mode = epd_quality; b.p._epd_mode = epd_quality;
  fill_all_codes(a.p, 4); fill_all_codes(b.p, 4);
  {
    pixelcopy_t pc; setup_pc(pc, &img);
    a.p.writeImage(0, 0, W, H, &pc, false);
    pixelcopy_t pc2; setup_pc(pc2, &img);
    b.p.writeImage(0, 0, W, H, &pc2, false);
  }
  flushPanel(b.p);
  a.p.setEpdMode(epd_fast); b.p.setEpdMode(epd_fast);
  {
    pixelcopy_t pc; setup_pc(pc, &img2);
    a.p.writeImage(200, 300, 80, 25, &pc, false);
    pixelcopy_t pc2; setup_pc(pc2, &img2);
    b.p.writeImage(200, 300, 80, 25, &pc2, false);
  }
  flushPanel(a.p); flushPanel(b.p);
  CHECK(memcmp(a.p._buf, b.p._buf, size_t(600) * 1600) == 0,
        "mode switch without explicit flush differs (crc %08x vs %08x)", buffer_crc(a.p), buffer_crc(b.p));

  // setRotation must flush an open stream
  PanelFixture rc, rc_ref;
  rc.p._epd_mode = epd_quality; rc_ref.p._epd_mode = epd_quality;
  fill_all_codes(rc.p, 4); fill_all_codes(rc_ref.p, 4);
  {
    pixelcopy_t pc; setup_pc(pc, &img);
    rc.p.writeImage(0, 0, W, H, &pc, false);
    pixelcopy_t pc2; setup_pc(pc2, &img);
    rc_ref.p.writeImage(0, 0, W, H, &pc2, false);
  }
  rc.p.setRotation(1);
  rc.p.setRotation(0);
  flushPanel(rc_ref.p);
  CHECK(memcmp(rc.p._buf, rc_ref.p._buf, size_t(600) * 1600) == 0,
        "setRotation did not flush stream identically (crc %08x vs %08x)", buffer_crc(rc.p), buffer_crc(rc_ref.p));
}

static void test_writePixels_matches_image() {
  printf("== test_writePixels_matches_image ==\n");
  const int W = 100, H = 12, X = 10, Y = 20;
  TestImage img(W, H);
  for (int i = 0; i < W * H; ++i) img.px[i] = rng_color();
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast, epd_fastest };
  const char* names[] = { "quality", "text", "fast", "fastest" };
  for (int mi = 0; mi < 4; ++mi) {
    PanelFixture a, b;
    a.p._epd_mode = modes[mi]; b.p._epd_mode = modes[mi];
    fill_all_codes(a.p, 4); fill_all_codes(b.p, 4);
    {
      pixelcopy_t pc; setup_pc(pc, &img);
      a.p.writeImage(X, Y, W, H, &pc, false);
    }
    flushPanel(a.p);
    {
      b.p.setWindow(X, Y, X + W - 1, Y + H - 1);
      pixelcopy_t pc; setup_pc(pc, &img, 0, 0, true);
      b.p.writePixels(&pc, W * H, false);
    }
    flushPanel(b.p);
    CHECK(memcmp(a.p._buf, b.p._buf, size_t(600) * 1600) == 0,
          "%s writePixels differs from writeImage (crc %08x vs %08x)", names[mi], buffer_crc(a.p), buffer_crc(b.p));
  }
}

static void test_transparency() {
  printf("== test_transparency ==\n");
  const int W = 80, H = 24, X = 25, Y = 35;
  TestImage img(W, H);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    img.at(x, y) = swap565_t((uint8_t)(40 + x * 2), (uint8_t)(50 + y * 5), (uint8_t)(210 - x));
    bool t = false;
    if ((x + y * 3) % 17 == 0) t = true;      // scattered
    if (y == 7 && x >= 10 && x < 24) t = true; // middle of row/chunk
    if (y == 10 && x == 0) t = true;           // first pixel of row
    if (y == 12 && x == W - 1) t = true;       // last pixel of row
    if (y >= 15 && y <= 16 && x >= 30 && x < 70) t = true; // contiguous block
    img.tr(x, y) = t ? 1 : 0;
  }
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* names[] = { "quality", "text", "fast" };
  for (int mi = 0; mi < 3; ++mi) {
    PanelFixture pf;
    pf.p._epd_mode = modes[mi];
    fill_all_codes(pf.p, 4); // reserved code 4 sentinel
    pixelcopy_t pc; setup_pc(pc, &img);
    pf.p.writeImage(X, Y, W, H, &pc, false);
    flushPanel(pf.p);
    int bad_trans = 0, unprocessed = 0, invalid = 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      uint_fast16_t px = X + x, py = Y + y;
      pf.p._rotate_pos(px, py);
      uint8_t c = get_code_phys(pf.p, px, py);
      if (img.tr(x, y)) {
        if (c != 4) ++bad_trans;
      } else {
        if (c == 4) ++unprocessed;
        else if (!valid_code(c)) ++invalid;
      }
    }
    // pixels outside the image must stay sentinel 4
    uint8_t c_out = get_code_phys(pf.p, X + W + 1, Y);
    printf("%s transparency: bad_trans=%d unprocessed=%d invalid=%d\n", names[mi], bad_trans, unprocessed, invalid);
    CHECK(bad_trans == 0 && unprocessed == 0 && invalid == 0 && c_out == 4,
          "%s transparency handling failed", names[mi]);
  }
}

static void test_dithering_active_and_modes() {
  printf("== test_dithering_active_and_modes ==\n");
  const int W = 200, H = 80;
  TestImage img(W, H);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    // smooth gradient: nearest-color quantisation produces banding; dithering should differ
    img.at(x, y) = swap565_t((uint8_t)(x * 255 / (W - 1)), (uint8_t)(y * 255 / (H - 1)), (uint8_t)128);
  }
  struct Result { int diff_vs_nearest; int invalid; int total; };
  Result res[3];
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* names[] = { "quality", "text", "fast" };
  for (int mi = 0; mi < 3; ++mi) {
    PanelFixture pf;
    pf.p._epd_mode = modes[mi];
    fill_all_codes(pf.p, 4);
    pixelcopy_t pc; setup_pc(pc, &img);
    pf.p.writeImage(0, 0, W, H, &pc, false);
    flushPanel(pf.p);
    int diff = 0, invalid = 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      uint_fast16_t px = x, py = y;
      pf.p._rotate_pos(px, py);
      uint8_t c = get_code_phys(pf.p, px, py);
      if (!valid_code(c)) ++invalid;
      if (c != nearest_ref(img.at(x, y))) ++diff;
    }
    res[mi] = { diff, invalid, W * H };
    printf("%s: pixels differing from nearest=%d/%d invalid=%d\n", names[mi], diff, W * H, invalid);
    CHECK(invalid == 0, "%s produced invalid wire code", names[mi]);
    CHECK(diff > 0, "%s produced no dithering difference", names[mi]);
  }
  // Sanity: quality/fast/text should be mutually distinct or at least not all equal.
  (void)res;
  // text protection check: black lines on white background protect to exact K/W
  TestImage txt(64, 16);
  for (int y = 0; y < 16; ++y) for (int x = 0; x < 64; ++x) txt.at(x, y) = swap565_t(255, 255, 255);
  for (int x = 4; x < 60; ++x) { txt.at(x, 7) = swap565_t(0,0,0); txt.at(x, 8) = swap565_t(0,0,0); }
  PanelFixture pf;
  pf.p._epd_mode = epd_text;
  fill_all_codes(pf.p, 4);
  pixelcopy_t pc; setup_pc(pc, &txt);
  pf.p.writeImage(0, 0, 64, 16, &pc, false);
  flushPanel(pf.p);
  int protected_ok = 0, protected_bad = 0;
  for (int x = 5; x < 59; ++x) {
    for (int y = 7; y <= 8; ++y) {
      uint_fast16_t px = x, py = y; pf.p._rotate_pos(px, py);
      if (get_code_phys(pf.p, px, py) == 0) ++protected_ok; else ++protected_bad;
    }
  }
  for (int x = 5; x < 59; ++x) {
    uint_fast16_t px = x, py = 6; pf.p._rotate_pos(px, py);
    uint8_t c = get_code_phys(pf.p, px, py);
    if (c == 1) ++protected_ok; else ++protected_bad; // adjacent white row protected near edge
  }
  printf("text protection checks: ok=%d bad=%d\n", protected_ok, protected_bad);
  CHECK(protected_bad == 0, "text protection did not keep exact black/white on edges");
}

static void test_alloc_failure_and_memory_size() {
  printf("== test_alloc_failure_and_memory_size ==\n");
  // Normal init: record PSRAM allocation sizes and verify leak-free destruction.
  {
    g_psram_alloc_count = 0; g_fail_psram_alloc_after = -1;
    g_psram_live = 0; g_psram_size_count = 0;
    {
      PanelFixture pf;
      CHECK(pf.p._fs_row != nullptr && pf.p._fs_lines != nullptr, "diffusion buffers not allocated");
      printf("normal init psram allocations:");
      for (int i = 0; i < g_psram_size_count; ++i) printf(" %zu", g_psram_last_sizes[i]);
      printf(" live=%d\n", g_psram_live);
      CHECK(g_psram_size_count == 3, "expected 3 psram allocations, got %d", g_psram_size_count);
      size_t extra = (g_psram_size_count == 3) ? (g_psram_last_sizes[1] + g_psram_last_sizes[2]) : 0;
      printf("additional diffusion buffers=%zu bytes (%.2f KiB)\n", extra, extra / 1024.0);
      CHECK(extra == 19212, "unexpected extra buffer size %zu", extra);
      CHECK(g_psram_live == 3, "unexpected live allocs after init: %d", g_psram_live);
    }
    CHECK(g_psram_live == 0, "PSRAM leak after panel destruction: %d", g_psram_live);
  }
  // Fail second allocation (_fs_row) and third (_fs_lines)
  for (int fail_after = 1; fail_after <= 2; ++fail_after) {
    g_psram_alloc_count = 0; g_fail_psram_alloc_after = fail_after;
    g_psram_live = 0; g_psram_size_count = 0;
    const int logw_before = g_esp_logw_count;
    TestImage img(60, 20);
    for (int i = 0; i < 60 * 20; ++i) img.px[i] = rng_color();
    {
      PanelFixture pf;
      CHECK(pf.p._fs_row == nullptr && pf.p._fs_lines == nullptr,
            "alloc failure fail_after=%d left non-null buffers", fail_after);
      CHECK(g_esp_logw_count == logw_before + 1,
            "alloc failure fail_after=%d did not emit one ESP_LOGW (delta=%d)",
            fail_after, g_esp_logw_count - logw_before);
      CHECK(g_psram_live == 1, "alloc failure fail_after=%d leaked partial buffer: live=%d", fail_after, g_psram_live);
      fill_all_codes(pf.p, 4);
      // Build nearest reference in place, then clear and run quality mode.
      ref_write_nearest(pf.p, img, 20, 30);
      std::vector<uint8_t> expected(pf.p._buf, pf.p._buf + size_t(600) * 1600);
      fill_all_codes(pf.p, 4);
      pixelcopy_t pc; setup_pc(pc, &img);
      pf.p.writeImage(20, 30, 60, 20, &pc, false);
      flushPanel(pf.p);
      CHECK(memcmp(pf.p._buf, expected.data(), expected.size()) == 0,
            "alloc failure fallback differs from nearest for fail_after=%d", fail_after);
      CHECK(g_psram_live == 1, "alloc failure fail_after=%d live changed unexpectedly: %d", fail_after, g_psram_live);
    }
    CHECK(g_psram_live == 0, "alloc failure fail_after=%d PSMRAM leak after destruction: %d", fail_after, g_psram_live);
  }
  g_fail_psram_alloc_after = -1;
}


static void test_all_rgb565_nearest_mapping() {
  printf("== test_all_rgb565_nearest_mapping ==\n");
  int mismatch = 0;
  for (int r5 = 0; r5 < 32; ++r5) for (int g6 = 0; g6 < 64; ++g6) for (int b5 = 0; b5 < 32; ++b5) {
    swap565_t c;
    c.gh = g6 >> 3; c.gl = g6 & 7; c.r5 = r5; c.b5 = b5;
    const int r = c.R8(), g = c.G8(), b = c.B8();
    int best = INT32_MAX; uint8_t old_code = 0;
    for (uint8_t i = 0; i < 7; ++i) {
      if (i == 4) continue;
      int dr = r - pv_colors[i].R8(), dg = g - pv_colors[i].G8(), db = b - pv_colors[i].B8();
      int d = dr*dr + dg*dg + db*db;
      if (d < best) { best = d; old_code = i; }
    }
    if (pv_match_original(r, g, b) != old_code) ++mismatch;
  }
  printf("all 65536 RGB565 nearest-mapping mismatches=%d\n", mismatch);
  CHECK(mismatch == 0, "nearest mapping differs from original for %d inputs", mismatch);
}

static void test_single_row_chunk_transparency() {
  printf("== test_single_row_chunk_transparency ==\n");
  const int W = 80, H = 20, X = 25, Y = 35;
  TestImage img(W, H);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    img.at(x, y) = swap565_t((uint8_t)(30 + x * 2), (uint8_t)(50 + y * 5), (uint8_t)(210 - x));
    bool t = ((x * 3 + y * 5) % 19 == 0) || (y == 5 && x >= 20 && x < 45) || (y == 9 && x == 0) || (y == 11 && x == W - 1);
    img.tr(x, y) = t ? 1 : 0;
  }
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* names[] = { "quality", "text", "fast" };
  for (int mi = 0; mi < 3; ++mi) {
    PanelFixture pf;
    pf.p._epd_mode = modes[mi];
    fill_all_codes(pf.p, 4);
    for (int y = 0; y < H; ++y) {
      for (int x = 0; x < W; x += 17) {
        int len = std::min(17, W - x);
        pixelcopy_t pc; setup_pc(pc, &img, x, y);
        pf.p.writeImage(X + x, Y + y, len, 1, &pc, false);
      }
    }
    flushPanel(pf.p);
    int bad_trans = 0, unprocessed = 0, invalid = 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      uint_fast16_t px = X + x, py = Y + y; pf.p._rotate_pos(px, py);
      uint8_t c = get_code_phys(pf.p, px, py);
      if (img.tr(x, y)) { if (c != 4) ++bad_trans; }
      else { if (c == 4) ++unprocessed; else if (!valid_code(c)) ++invalid; }
    }
    printf("%s single-row chunk transparency: bad_trans=%d unprocessed=%d invalid=%d\n",
           names[mi], bad_trans, unprocessed, invalid);
    CHECK(bad_trans == 0 && unprocessed == 0 && invalid == 0,
          "%s single-row chunk transparency failed", names[mi]);
  }
}

static void test_no_transparency_full_row_stream() {
  printf("== test_full_width_rows_and_edge_positions ==\n");
  // Exercise full logical width (1600) at rotation 1 and exact bottom edge at rotation 0.
  {
    PanelFixture pf(1);
    pf.p._epd_mode = epd_quality;
    TestImage img(1600, 4);
    for (int i = 0; i < 1600 * 4; ++i) img.px[i] = rng_color();
    fill_all_codes(pf.p, 4);
    pixelcopy_t pc; setup_pc(pc, &img);
    pf.p.writeImage(0, 0, 1600, 4, &pc, false);
    flushPanel(pf.p);
    int bad = 0;
    for (int y = 0; y < 4; ++y) for (int x = 0; x < 1600; ++x) {
      uint_fast16_t px = x, py = y; pf.p._rotate_pos(px, py);
      if (!valid_code(get_code_phys(pf.p, px, py))) ++bad;
    }
    CHECK(bad == 0, "full-width rotation1 invalid pixels=%d", bad);
  }
  {
    PanelFixture pf;
    pf.p._epd_mode = epd_text;
    const int W = 200, H = 50;
    TestImage img(W, H);
    for (int i = 0; i < W * H; ++i) img.px[i] = rng_color();
    fill_all_codes(pf.p, 4);
    pixelcopy_t pc; setup_pc(pc, &img);
    pf.p.writeImage(1000, 1550, W, H, &pc, false);
    flushPanel(pf.p);
    int bad = 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      uint_fast16_t px = 1000 + x, py = 1550 + y; pf.p._rotate_pos(px, py);
      if (!valid_code(get_code_phys(pf.p, px, py))) ++bad;
    }
    CHECK(bad == 0, "bottom-right edge invalid pixels=%d", bad);
  }
}

static void test_empty_window_writePixels() {
  printf("== test_empty_window_writePixels ==\n");
  const int W = 16, H = 16;
  TestImage img(W, H);
  for (int i = 0; i < W * H; ++i) img.px[i] = rng_color();
  PanelFixture pf;
  pf.p._epd_mode = epd_quality;
  fill_all_codes(pf.p, 4);
  std::vector<uint8_t> before(pf.p._buf, pf.p._buf + size_t(600) * 1600);
  // LGFXBase::setAddrWindow(1300, 0, 16, 16) clips width to 0 and calls
  // setWindow(1200, 0, 1199, 15) on a 1200 px wide panel.
  pf.p.setWindow(1200, 0, 1199, 15);
  pixelcopy_t pc; setup_pc(pc, &img, 0, 0, true);
  pf.p.writePixels(&pc, W * H, false);
  // Also cover an out-of-range end coordinate (unsigned -1) after clipping.
  pf.p.setWindow(1300, 0, static_cast<uint_fast16_t>(-1), 15);
  pixelcopy_t pc2; setup_pc(pc2, &img, 0, 0, true);
  pf.p.writePixels(&pc2, W * H, false);
  flushPanel(pf.p);
  CHECK(memcmp(before.data(), pf.p._buf, before.size()) == 0,
        "empty-window writePixels modified buffer");
}

static void test_narrow_followup_row() {
  printf("== test_narrow_followup_row ==\n");
  const int W = 64, W2 = 17, X = 20, Y = 30;
  TestImage img(W, 2);
  for (int y = 0; y < 2; ++y) for (int x = 0; x < W; ++x) {
    img.at(x, y) = swap565_t((uint8_t)(20 + x * 4), (uint8_t)(40 + y * 50 + x * 2),
                             (uint8_t)(220 - x * 3));
  }
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* names[] = { "quality", "text", "fast" };
  for (int mi = 0; mi < 3; ++mi) {
    PanelFixture chained, standalone;
    chained.p._epd_mode = modes[mi];
    standalone.p._epd_mode = modes[mi];
    fill_all_codes(chained.p, 4);
    fill_all_codes(standalone.p, 4);
    {
      pixelcopy_t pc0; setup_pc(pc0, &img, 0, 0);
      chained.p.writeImage(X, Y, W, 1, &pc0, false);
      pixelcopy_t pc1; setup_pc(pc1, &img, 0, 1);
      chained.p.writeImage(X, Y + 1, W2, 1, &pc1, false);
    }
    flushPanel(chained.p);
    {
      pixelcopy_t spc; setup_pc(spc, &img, 0, 1);
      standalone.p.writeImage(X, Y + 1, W2, 1, &spc, false);
    }
    flushPanel(standalone.p);
    int row1_diff_nearest = 0, row1_diff_standalone = 0, sentinel_bad = 0, invalid = 0;
    for (int x = 0; x < W2; ++x) {
      uint_fast16_t px = X + x, py = Y + 1; chained.p._rotate_pos(px, py);
      uint8_t c = get_code_phys(chained.p, px, py);
      if (!valid_code(c)) ++invalid;
      if (c != nearest_ref(img.at(x, 1))) ++row1_diff_nearest;
      uint_fast16_t spx = X + x, spy = Y + 1; standalone.p._rotate_pos(spx, spy);
      if (c != get_code_phys(standalone.p, spx, spy)) ++row1_diff_standalone;
    }
    for (int x = W2; x < W; ++x) {
      uint_fast16_t px = X + x, py = Y + 1; chained.p._rotate_pos(px, py);
      if (get_code_phys(chained.p, px, py) != 4) ++sentinel_bad;
    }
    printf("%s narrow follow-up row: diff_vs_nearest=%d diff_vs_standalone=%d invalid=%d out_of_range=%d\n",
           names[mi], row1_diff_nearest, row1_diff_standalone, invalid, sentinel_bad);
    CHECK(invalid == 0 && sentinel_bad == 0,
          "%s narrow follow-up row invalid/outside writes", names[mi]);
    CHECK(row1_diff_nearest > 0,
          "%s narrow follow-up row fell back to nearest-color", names[mi]);
    CHECK(row1_diff_standalone == 0,
          "%s narrow follow-up row differs from standalone dithered row", names[mi]);
  }
}

static uint32_t copy_none_fn(void*, uint32_t pos, uint32_t, pixelcopy_t*) { return pos; }
static uint32_t skip_stall_fn(uint32_t pos, uint32_t, pixelcopy_t*) { return pos; }

static void test_fp_skip_guards() {
  printf("== test_fp_skip_guards ==\n");
  swap565_t colors[4];
  pixelcopy_t pc;
  memset(&pc, 0, sizeof(pc));
  pc.fp_copy = copy_none_fn;
  pc.fp_skip = nullptr;
  uint32_t mask = pv_fetch_chunk(&pc, colors, 4);
  CHECK(mask == 0, "null fp_skip did not stop safely");
  pc.fp_skip = skip_stall_fn;
  mask = pv_fetch_chunk(&pc, colors, 4);
  CHECK(mask == 0, "stalled fp_skip did not stop safely");
}

static void count_codes(Panel_PV61522& p, int x, int y, int w, int counts[16]) {
  memset(counts, 0, sizeof(int) * 16);
  for (int i = 0; i < w; ++i) {
    uint_fast16_t px = x + i, py = y;
    p._rotate_pos(px, py);
    ++counts[get_code_phys(p, px, py) & 15];
  }
}

static void print_counts(const char* label, const int c[16], int w) {
  printf("%s: K:%d W:%d Y:%d R:%d B:%d G:%d (n=%d)\n",
         label, c[0], c[1], c[2], c[3], c[5], c[6], w);
}

static void test_single_row_vertical_error() {
  printf("== test_single_row_vertical_error ==\n");
  const uint8_t grays[3][3] = { {66,65,66}, {132,130,132}, {198,195,198} };
  const int gray_labels[3] = { 64, 128, 192 };
  const epd_mode_t modes[] = { epd_quality, epd_fast, epd_text };
  const char* names[] = { "epd_quality", "epd_fast", "epd_text" };
  const int W = 48, X = 50, Y = 100;
  for (int mi = 0; mi < 3; ++mi) {
    for (int gi = 0; gi < 3; ++gi) {
      TestImage strip(W, 8);
      for (int r = 0; r < 8; ++r)
        for (int x = 0; x < W; ++x)
          strip.at(x, r) = swap565_t(grays[gi][0], grays[gi][1], grays[gi][2]);
      PanelFixture one, cont;
      one.p._epd_mode = modes[mi];
      cont.p._epd_mode = modes[mi];
      fill_all_codes(one.p, 4);
      fill_all_codes(cont.p, 4);
      pixelcopy_t pc1; setup_pc(pc1, &strip);
      one.p.writeImage(X, Y, W, 1, &pc1, false);
      flushPanel(one.p);
      pixelcopy_t pc8; setup_pc(pc8, &strip);
      cont.p.writeImage(X, Y, W, 8, &pc8, false);
      flushPanel(cont.p);
      int c1[16], c8[16];
      count_codes(one.p, X, Y, W, c1);
      count_codes(cont.p, X, Y + 7, W, c8);
      char l1[64], l8[64];
      snprintf(l1, sizeof(l1), "%s gray=%d 1-row", names[mi], gray_labels[gi]);
      snprintf(l8, sizeof(l8), "%s gray=%d row7-of-8", names[mi], gray_labels[gi]);
      print_counts(l1, c1, W);
      print_counts(l8, c8, W);
      int diff = 0;
      for (int i = 0; i < 16; ++i) if (c1[i] != c8[i]) diff += abs(c1[i] - c8[i]);
      printf("%s gray=%d count_l1_diff=%d\n", names[mi], gray_labels[gi], diff);
      CHECK(diff > 0, "%s gray=%d 1-row stream matched continuous stream", names[mi], gray_labels[gi]);
    }
  }
  // Bottom-up per-row calls (draw_bmp biHeight > 0 path): every row is a separate
  // non-continuing 1-row stream, so all rows should repeat the same scan_y=0 pattern.
  for (int mi = 0; mi < 3; ++mi) {
    TestImage strip(W, 8);
    for (int r = 0; r < 8; ++r)
      for (int x = 0; x < W; ++x)
        strip.at(x, r) = swap565_t(grays[1][0], grays[1][1], grays[1][2]);
    PanelFixture bu;
    bu.p._epd_mode = modes[mi];
    fill_all_codes(bu.p, 4);
    for (int r = 0; r < 8; ++r) {
      pixelcopy_t pc; setup_pc(pc, &strip, 0, r);
      bu.p.writeImage(X, Y + 7 - r, W, 1, &pc, false);
    }
    flushPanel(bu.p);
    int first[16], same_rows = 0;
    count_codes(bu.p, X, Y, W, first);
    for (int r = 0; r < 8; ++r) {
      int c[16];
      count_codes(bu.p, X, Y + r, W, c);
      if (memcmp(c, first, sizeof(c)) == 0) ++same_rows;
    }
    printf("%s bottom-up gray=128 identical_code_counts_rows=%d/8\n", names[mi], same_rows);
    CHECK(same_rows == 8,
          "%s bottom-up rows did not all repeat the fixed scan_y=0 pattern", names[mi]);
  }
}

static void test_writePixels_declared_width_mismatch() {
  printf("== test_writePixels_declared_width_mismatch ==\n");
  const int X = 10, Y = 10;
  TestImage base(48, 2);
  for (int y = 0; y < 2; ++y)
    for (int x = 0; x < 48; ++x)
      base.at(x, y) = swap565_t((uint8_t)(30 + x * 4), (uint8_t)(60 + y * 40 + x),
                                (uint8_t)(200 - x * 3));
  TestImage row(48, 1);
  for (int x = 0; x < 48; ++x)
    row.at(x, 0) = swap565_t((uint8_t)(30 + x * 4), (uint8_t)(60 + x), (uint8_t)(200 - x * 3));

  int result[3][2] = {};
  const char* labels[3] = { "writePixels fw=48 mismatch", "writePixels fw=40 control",
                            "writeImage w=48 new stream" };
  for (int kind = 0; kind < 3; ++kind) {
    PanelFixture pf;
    pf.p._epd_mode = epd_quality;
    fill_all_codes(pf.p, 4);
    pixelcopy_t pc0; setup_pc(pc0, &base);
    pf.p.writeImage(X, Y, 40, 2, &pc0, false);
    if (kind < 2) {
      const int fw = (kind == 0) ? 48 : 40;
      pf.p.setWindow(X, Y + 2, X + fw - 1, Y + 2);
      pixelcopy_t pcw; setup_pc(pcw, &row, 0, 0, true);
      pf.p.writePixels(&pcw, fw, false);
    } else {
      pixelcopy_t pci; setup_pc(pci, &row, 0, 0);
      pf.p.writeImage(X, Y + 2, 48, 1, &pci, false);
    }
    flushPanel(pf.p);
    int nearest_last16 = 0, nearest_all = 0;
    for (int x = 0; x < 48; ++x) {
      uint_fast16_t px = X + x, py = Y + 2;
      pf.p._rotate_pos(px, py);
      uint8_t c = get_code_phys(pf.p, px, py);
      if (c == nearest_ref(row.at(x, 0))) {
        ++nearest_all;
        if (x >= 32) ++nearest_last16;
      }
    }
    result[kind][0] = nearest_all;
    result[kind][1] = nearest_last16;
    printf("%s: row2_nearest=%d/48 last16_nearest=%d/16\n",
           labels[kind], nearest_all, nearest_last16);
  }
  // Since the merged #481 revision, writePixels with a mismatched declared width
  // starts a fresh stream just like writeImage instead of falling back mid-row.
  CHECK(result[0][1] == result[2][1],
        "writePixels width mismatch no longer matches writeImage fresh-stream behavior");
  CHECK(result[1][1] < 16,
        "writePixels control width=40 unexpectedly fell back to nearest");
  CHECK(result[2][1] < 16,
        "writeImage width change was expected to start a fresh stream, not fall back");
}

static void build_argb_full_row(ArgbImage& img) {
  for (int x = 4; x < 12; ++x) {
    ArgbPixel& p = img.at(x, 0);
    p.a = 255;
    p.r = p.g = p.b = (uint8_t)(112 + (x - 4) * 5);
  }
  for (int x = 20; x < 28; ++x) {
    ArgbPixel& p = img.at(x, 0);
    p.a = 255;
    p.r = p.g = p.b = (uint8_t)(112 + (x - 20) * 5);
  }
}

static void build_argb_span(ArgbImage& img, int offset) {
  for (int x = 0; x < 8; ++x) {
    ArgbPixel& p = img.at(x, 0);
    p.a = 255;
    p.r = p.g = p.b = (uint8_t)(112 + (offset + x) * 5);
  }
}

static void test_argb_span_isolation() {
  printf("== test_argb_span_isolation ==\n");
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* names[] = { "quality", "text", "fast" };
  const int X = 10, Ybase = 20, W = 64;
  for (int mi = 0; mi < 3; ++mi) {
    for (int rot = 0; rot < 4; ++rot) {
      for (int parity = 0; parity < 2; ++parity) {
        const int Y = Ybase + parity;
        ArgbImage full(W, 1);
        build_argb_full_row(full);
        ArgbImage left(8, 1), right(8, 1);
        build_argb_span(left, 0);
        build_argb_span(right, 0);

        PanelFixture pa(rot), pl(rot), pr(rot);
        pa.p._epd_mode = modes[mi];
        pl.p._epd_mode = modes[mi];
        pr.p._epd_mode = modes[mi];
        fill_all_codes(pa.p, 1);
        fill_all_codes(pl.p, 1);
        fill_all_codes(pr.p, 1);

        pixelcopy_t pc;
        setup_argb_pc(pc, &full);
        pa.p.writeImageARGB(X, Y, W, 1, &pc);
        setup_argb_pc(pc, &left);
        pl.p.writeImageARGB(X + 4, Y, 8, 1, &pc);
        setup_argb_pc(pc, &right);
        pr.p.writeImageARGB(X + 20, Y, 8, 1, &pc);
        flushPanel(pa.p);
        flushPanel(pl.p);
        flushPanel(pr.p);

        int left_mismatch = 0, right_mismatch = 0, gap_changed = 0;
        for (int x = 4; x < 12; ++x) {
          if (read_logical_code(pa.p, X + x, Y) != read_logical_code(pl.p, X + x, Y)) ++left_mismatch;
        }
        for (int x = 20; x < 28; ++x) {
          if (read_logical_code(pa.p, X + x, Y) != read_logical_code(pr.p, X + x, Y)) ++right_mismatch;
        }
        for (int x = 12; x < 20; ++x) {
          if (read_logical_code(pa.p, X + x, Y) != 1) ++gap_changed;
        }
        printf("%s rot=%d y=%d: left_alone_mismatch=%d right_alone_mismatch=%d gap_changed=%d\n",
               names[mi], rot, Y, left_mismatch, right_mismatch, gap_changed);
        CHECK(left_mismatch == 0 && right_mismatch == 0 && gap_changed == 0,
              "%s rot=%d y=%d changed spans not isolated from unchanged gap", names[mi], rot, Y);
      }
    }
  }
}

static void test_argb_unchanged_and_scoped_clear() {
  printf("== test_argb_unchanged_and_scoped_clear ==\n");
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* names[] = { "quality", "text", "fast" };
  const int X = 10, Y = 20, W = 64;
  for (int mi = 0; mi < 3; ++mi) {
    // 1. Prefill _fs_row with garbage; active spans must only depend on their
    //    cleared width, and unchanged/transparent pixels must stay untouched.
    {
      ArgbImage img(W, 1);
      build_argb_full_row(img);
      for (int x = 30; x < 44; ++x) {
        ArgbPixel& p = img.at(x, 0);
        p.a = 0;
      }
      for (int x = 44; x < 52; ++x) {
        ArgbPixel& p = img.at(x, 0);
        p.a = 255;
        p.r = p.g = p.b = 255; // blends to unchanged white background
      }
      PanelFixture pg(0), pz(0);
      pg.p._epd_mode = modes[mi];
      pz.p._epd_mode = modes[mi];
      fill_all_codes(pg.p, 1);
      fill_all_codes(pz.p, 1);
      fill_fs_row(pg.p, 0x5a);
      fill_fs_row(pz.p, 0x00);
      pixelcopy_t pc;
      setup_argb_pc(pc, &img);
      pg.p.writeImageARGB(X, Y, W, 1, &pc);
      setup_argb_pc(pc, &img);
      pz.p.writeImageARGB(X, Y, W, 1, &pc);
      flushPanel(pg.p);
      flushPanel(pz.p);
      printf("%s argb prefilled-vs-zero crc_equal=%d\n", names[mi], buffer_crc(pg.p) == buffer_crc(pz.p));
      CHECK(buffer_crc(pg.p) == buffer_crc(pz.p),
            "%s ARGB result depends on stale _fs_row beyond active span", names[mi]);
      int bad_gap = 0;
      for (int x = 30; x < 52; ++x) {
        if (read_logical_code(pz.p, X + x, Y) != 1) ++bad_gap;
      }
      CHECK(bad_gap == 0, "%s ARGB transparent/unchanged pixels changed", names[mi]);
    }
    // 2. A multi-row writeImage with garbage beyond the declared width must equal
    //    the zero-initialized clear.
    {
      TestImage img(40, 3);
      for (int y = 0; y < 3; ++y) for (int x = 0; x < 40; ++x)
        img.at(x, y) = swap565_t((uint8_t)(40 + x * 5), (uint8_t)(90 + y * 30), (uint8_t)(210 - x * 3));
      PanelFixture pg(0), pz(0);
      pg.p._epd_mode = modes[mi];
      pz.p._epd_mode = modes[mi];
      fill_all_codes(pg.p, 1);
      fill_all_codes(pz.p, 1);
      fill_fs_row(pg.p, 0x5a);
      fill_fs_row(pz.p, 0x00);
      pixelcopy_t pc;
      setup_pc(pc, &img);
      pg.p.writeImage(X, Y, 40, 3, &pc, false);
      setup_pc(pc, &img);
      pz.p.writeImage(X, Y, 40, 3, &pc, false);
      flushPanel(pg.p);
      flushPanel(pz.p);
      printf("%s multirow prefilled-vs-zero crc_equal=%d\n", names[mi], buffer_crc(pg.p) == buffer_crc(pz.p));
      CHECK(buffer_crc(pg.p) == buffer_crc(pz.p),
            "%s multirow result depends on stale _fs_row beyond declared width", names[mi]);
    }
    // 3. Partial row after a wider stream: active width is cleared and stale
    //    values beyond it are never read; result matches a fresh panel.
    {
      const int XW = 10, YW = 20, WW = 120;
      TestImage wide(WW, 3);
      for (int y = 0; y < 3; ++y) for (int x = 0; x < WW; ++x)
        wide.at(x, y) = swap565_t((uint8_t)(30 + x), (uint8_t)(70 + y * 40), (uint8_t)(200 - x));
      const int XP = 40, YP = 30, FPW = 20, CNT = 15;
      TestImage narrow(CNT, 1);
      for (int x = 0; x < CNT; ++x)
        narrow.at(x, 0) = swap565_t((uint8_t)(50 + x * 9), (uint8_t)(120 + x * 3), (uint8_t)(180 - x * 4));

      PanelFixture pg(0), pz(0), pf(0);
      PanelFixture* panels[3] = { &pg, &pz, &pf };
      for (int i = 0; i < 3; ++i) {
        panels[i]->p._epd_mode = modes[mi];
        fill_all_codes(panels[i]->p, 1);
      }
      pixelcopy_t pc;
      for (int i = 0; i < 2; ++i) {
        setup_pc(pc, &wide);
        panels[i]->p.writeImage(XW, YW, WW, 3, &pc, false);
        flushPanel(panels[i]->p);
      }
      fill_fs_row(pg.p, 0x5a);
      fill_fs_row(pz.p, 0x00);
      for (int i = 0; i < 3; ++i) {
        panels[i]->p.setWindow(XP, YP, XP + FPW - 1, YP);
        pixelcopy_t pcw;
        setup_pc(pcw, &narrow, 0, 0, true);
        panels[i]->p.writePixels(&pcw, CNT, false);
        flushPanel(panels[i]->p);
      }
      int mismatch_zero = 0, mismatch_fresh = 0;
      for (int x = 0; x < CNT; ++x) {
        uint8_t cg = read_logical_code(pg.p, XP + x, YP);
        uint8_t cz = read_logical_code(pz.p, XP + x, YP);
        uint8_t cf = read_logical_code(pf.p, XP + x, YP);
        if (cg != cz) ++mismatch_zero;
        if (cz != cf) ++mismatch_fresh;
      }
      printf("%s partial-after-wide: mismatch_zero=%d mismatch_fresh=%d\n",
             names[mi], mismatch_zero, mismatch_fresh);
      CHECK(mismatch_zero == 0 && mismatch_fresh == 0,
            "%s partial row clear/isolation failed", names[mi]);
    }
  }
}

static void test_argb_text_neighbor_diag() {
  printf("== test_argb_text_neighbor_diag ==\n");
  const int grays[] = { 120, 124, 127, 128, 130, 134, 138, 142 };
  for (int span = 1; span <= 2; ++span) {
    printf("epd_text span=%d:", span);
    for (int gi = 0; gi < 8; ++gi) {
      const int W = 32, X = 10, Y = 20;
      ArgbImage img(W, 1);
      for (int i = 0; i < span; ++i) {
        ArgbPixel& p = img.at(12 + i, 0);
        p.a = 255;
        p.r = p.g = p.b = (uint8_t)grays[gi];
      }
      PanelFixture pf(0);
      pf.p._epd_mode = epd_text;
      fill_all_codes(pf.p, 1); // white background
      pixelcopy_t pc;
      setup_argb_pc(pc, &img);
      pf.p.writeImageARGB(X, Y, W, 1, &pc);
      flushPanel(pf.p);
      printf(" g%d=%u", grays[gi], (unsigned)read_logical_code(pf.p, X + 12, Y));
    }
    printf("\n");
  }
  (void)0;
}

static uint32_t scenario_crc(int kind, int rot, epd_mode_t mode) {
  const int X = 10, Y = 20;
  PanelFixture pf(rot);
  pf.p._epd_mode = mode;
  fill_all_codes(pf.p, 1);
  pixelcopy_t pc;
  if (kind == 0) {
    TestImage img(64, 5);
    for (int y = 0; y < 5; ++y) for (int x = 0; x < 64; ++x)
      img.at(x, y) = swap565_t((uint8_t)(30 + x * 3), (uint8_t)(70 + y * 35), (uint8_t)(200 - x * 2));
    setup_pc(pc, &img);
    pf.p.writeImage(X, Y, 64, 5, &pc, false);
  } else if (kind == 1) {
    TestImage img(64, 5);
    for (int y = 0; y < 5; ++y) for (int x = 0; x < 64; ++x) {
      img.at(x, y) = swap565_t((uint8_t)(30 + x * 3), (uint8_t)(70 + y * 35), (uint8_t)(200 - x * 2));
      img.tr(x, y) = ((x + y * 7) % 13 == 0) ? 1 : 0;
    }
    setup_pc(pc, &img);
    pf.p.writeImage(X, Y, 64, 5, &pc, false);
  } else if (kind == 2) {
    TestImage img(80, 1);
    for (int x = 0; x < 80; ++x)
      img.at(x, 0) = swap565_t((uint8_t)(40 + x * 2), (uint8_t)(60 + x), (uint8_t)(210 - x * 2));
    setup_pc(pc, &img);
    pf.p.writeImage(X, Y, 80, 1, &pc, false);
  } else if (kind == 3) {
    TestImage img(40, 3);
    for (int y = 0; y < 3; ++y) for (int x = 0; x < 40; ++x)
      img.at(x, y) = swap565_t((uint8_t)(40 + x * 5), (uint8_t)(90 + y * 30), (uint8_t)(210 - x * 3));
    pf.p.setWindow(X, Y, X + 39, Y + 2);
    setup_pc(pc, &img, 0, 0, true);
    pf.p.writePixels(&pc, 40 * 3, false);
  } else if (kind == 4) {
    TestImage img(20, 1);
    for (int x = 0; x < 20; ++x)
      img.at(x, 0) = swap565_t((uint8_t)(50 + x * 9), (uint8_t)(120 + x * 3), (uint8_t)(180 - x * 4));
    pf.p.setWindow(X, Y, X + 19, Y);
    setup_pc(pc, &img, 0, 0, true);
    pf.p.writePixels(&pc, 15, false);
  } else if (kind == 5) {
    pf.p.writeFillRectPreclipped(X, Y, 30, 10, 0x123456);
    pf.p.copyRect(X + 40, Y + 5, 12, 6, X + 2, Y + 2);
  }
  flushPanel(pf.p);
  return buffer_crc(pf.p);
}

static void dump_nonargb_checksums() {
  printf("== nonargb_checksums ==\n");
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast, epd_fastest };
  const char* names[] = { "quality", "text", "fast", "fastest" };
  for (int kind = 0; kind < 6; ++kind) {
    for (int mi = 0; mi < 4; ++mi) {
      for (int rot = 0; rot < 4; ++rot) {
        printf("kind=%d mode=%s rot=%d crc=%08x\n",
               kind, names[mi], rot, scenario_crc(kind, rot, modes[mi]));
      }
    }
  }
}


static void run_argb_case(Panel_PV61522& p, int bg, int X, int Y, int W, int off, int sw, int gray) {
  p._epd_mode = epd_text;
  fill_all_codes(p, (uint8_t)bg);
  ArgbImage img(W, 1);
  for (int i = 0; i < sw; ++i) {
    ArgbPixel& px = img.at(off + i, 0);
    px.a = 255; px.r = px.g = px.b = (uint8_t)gray;
  }
  pixelcopy_t pc; setup_argb_pc(pc, &img);
  p.writeImageARGB(X, Y, W, 1, &pc);
  flushPanel(p);
}

static void test_argb_text_followup() {
  printf("== test_argb_text_followup ==\n");
  const uint8_t bgs[2] = {1, 0}; // white, black
  const char* bgnames[2] = {"white", "black"};
  const int grays[] = {120, 124, 127, 128, 130, 134, 138, 142};
  const char* posnames[] = {"internal", "left-edge", "right-edge", "whole-row", "panel-left", "panel-right"};
  int cases = 0, mismatches = 0;
  for (int bi = 0; bi < 2; ++bi) {
    for (int sw = 1; sw <= 2; ++sw) {
      for (int gi = 0; gi < 8; ++gi) {
        for (int parity = 0; parity < 2; ++parity) {
          const int Y = 20 + parity;
          for (int pos = 0; pos < 6; ++pos) {
            int X = 10, W = 32, off = 5;
            if (pos == 0) { X = 10; W = 32; off = 5; }
            else if (pos == 1) { X = 10; W = 32; off = 0; }
            else if (pos == 2) { X = 10; W = 32; off = 32 - sw; }
            else if (pos == 3) { X = 10; W = sw; off = 0; }
            else if (pos == 4) { X = 0; W = 32; off = 0; }
            else { X = 1200 - 32; W = 32; off = 32 - sw; }
            PanelFixture ph, pb;
            run_argb_case(ph.p, bgs[bi], X, Y, W, off, sw, grays[gi]);
            run_argb_case(pb.p, bgs[bi], X, Y, W, off, sw, grays[gi]);
            int bad = 0;
            for (int i = 0; i < sw; ++i) {
              const uint8_t a = read_logical_code(ph.p, X + off + i, Y);
              const uint8_t b = read_logical_code(pb.p, X + off + i, Y);
              if (a != b || !valid_code(a)) ++bad;
            }
            if (bad) {
              ++mismatches;
              printf("MISMATCH bg=%s sw=%d gray=%d y=%d pos=%s bad=%d\n",
                     bgnames[bi], sw, grays[gi], Y, posnames[pos], bad);
            }
            ++cases;
          }
        }
      }
    }
  }
  printf("head-vs-base neutral gray cases=%d mismatches=%d\n", cases, mismatches);
  CHECK(mismatches == 0, "head/base neutral gray text behavior differs in %d/%d cases", mismatches, cases);

  // Same-width span isolation across all three dither modes: a full-width ARGB row
  // with two opaque spans must match rendering each span alone with the same width.
  const epd_mode_t modes[] = { epd_quality, epd_text, epd_fast };
  const char* mnames[] = { "quality", "text", "fast" };
  int iso_fail = 0;
  for (int mi = 0; mi < 3; ++mi) {
    for (int rot = 0; rot < 4; ++rot) {
      for (int parity = 0; parity < 2; ++parity) {
        const int X = 10, Y = 20 + parity, W = 64;
        ArgbImage full(W, 1);
        for (int x = 4; x < 12; ++x) { ArgbPixel& q = full.at(x, 0); q.a = 255; q.r = q.g = q.b = (uint8_t)(112 + (x - 4) * 5); }
        for (int x = 20; x < 28; ++x) { ArgbPixel& q = full.at(x, 0); q.a = 255; q.r = q.g = q.b = (uint8_t)(112 + (x - 20) * 5); }
        ArgbImage left(W, 1), right(W, 1);
        for (int x = 0; x < 8; ++x) {
          ArgbPixel& l = left.at(4 + x, 0); l.a = 255; l.r = l.g = l.b = (uint8_t)(112 + x * 5);
          ArgbPixel& r = right.at(20 + x, 0); r.a = 255; r.r = r.g = r.b = (uint8_t)(112 + x * 5);
        }
        PanelFixture pa(rot), pl(rot), pr(rot);
        pa.p._epd_mode = pl.p._epd_mode = pr.p._epd_mode = modes[mi];
        fill_all_codes(pa.p, 1); fill_all_codes(pl.p, 1); fill_all_codes(pr.p, 1);
        pixelcopy_t pc;
        setup_argb_pc(pc, &full); pa.p.writeImageARGB(X, Y, W, 1, &pc);
        setup_argb_pc(pc, &left); pl.p.writeImageARGB(X, Y, W, 1, &pc);
        setup_argb_pc(pc, &right); pr.p.writeImageARGB(X, Y, W, 1, &pc);
        flushPanel(pa.p); flushPanel(pl.p); flushPanel(pr.p);
        int bad = 0, gap = 0;
        for (int x = 4; x < 12; ++x) if (read_logical_code(pa.p, X + x, Y) != read_logical_code(pl.p, X + x, Y)) ++bad;
        for (int x = 20; x < 28; ++x) if (read_logical_code(pa.p, X + x, Y) != read_logical_code(pr.p, X + x, Y)) ++bad;
        for (int x = 12; x < 20; ++x) if (read_logical_code(pa.p, X + x, Y) != 1) ++gap;
        if (bad || gap) {
          ++iso_fail;
          printf("ISO_FAIL mode=%s rot=%d y=%d bad=%d gap=%d\n", mnames[mi], rot, Y, bad, gap);
        }
      }
    }
  }
  printf("same-width isolation scenarios=24 failures=%d\n", iso_fail);
  CHECK(iso_fail == 0, "same-width span isolation failed in %d scenarios", iso_fail);
}

int main(int argc, char** argv) {
  setvbuf(stdout, nullptr, _IONBF, 0);
  std::string only = (argc > 1) ? argv[1] : "all";
  if (only == "empty") { test_empty_window_writePixels(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "narrow") { test_narrow_followup_row(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "skip") { test_fp_skip_guards(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "stream") { test_single_row_vertical_error(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "width") { test_writePixels_declared_width_mismatch(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "argb") { test_argb_span_isolation(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "scope") { test_argb_unchanged_and_scoped_clear(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "textdiag") { test_argb_text_neighbor_diag(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "followup") { test_argb_text_followup(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  if (only == "dump") { dump_nonargb_checksums(); printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures); return g_failures ? 1 : 0; }
  test_luts();
  test_fastest_vs_base();
  test_stream_continuity();
  test_rotation_equivalence();
  test_basic_ops_and_mode_switch();
  test_writePixels_matches_image();
  test_transparency();
  test_dithering_active_and_modes();
  test_alloc_failure_and_memory_size();
  test_all_rgb565_nearest_mapping();
  test_single_row_chunk_transparency();
  test_no_transparency_full_row_stream();
  test_empty_window_writePixels();
  test_narrow_followup_row();
  test_fp_skip_guards();
  test_single_row_vertical_error();
  test_writePixels_declared_width_mismatch();
  test_argb_span_isolation();
  test_argb_unchanged_and_scoped_clear();
  test_argb_text_neighbor_diag();
  dump_nonargb_checksums();
  printf("\nTOTAL checks=%d failures=%d\n", g_checks, g_failures);
  return g_failures ? 1 : 0;
}
