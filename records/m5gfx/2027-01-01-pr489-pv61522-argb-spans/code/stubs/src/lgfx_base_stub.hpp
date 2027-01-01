#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <climits>
namespace lgfx { inline namespace v1 {
enum color_depth_t { rgb565_2Byte = 1, rgb332_1Byte = 2 };
namespace epd_mode { enum epd_mode_t : uint8_t { epd_quality=1, epd_text=2, epd_fast=3, epd_fastest=4 }; }
using namespace epd_mode;
constexpr uint16_t swap565(uint8_t r, uint8_t g, uint8_t b) { return (((r >> 3) << 3) + (g >> 5)) | (((g >> 2) << 5) | (b >> 3)) << 8; }
struct swap565_t {
  union { struct { uint16_t gh:3; uint16_t r5:5; uint16_t b5:5; uint16_t gl:3; }; uint16_t raw; };
  constexpr swap565_t() : raw(0) {}
  constexpr swap565_t(const swap565_t&) = default;
  constexpr swap565_t(uint8_t r8, uint8_t g8, uint8_t b8) : raw(swap565(r8,g8,b8)) {}
  constexpr swap565_t(uint16_t s) : raw(s) {}
  inline swap565_t& operator=(const swap565_t&) = default;
  static constexpr color_depth_t depth = rgb565_2Byte;
  inline constexpr uint8_t R8() const { return (r5 << 3) + (r5 >> 2); }
  inline constexpr uint8_t G8() const { return (((gh << 3) + gl) << 2) + (gh >> 1); }
  inline constexpr uint8_t B8() const { return (b5 << 3) + (b5 >> 2); }
};
struct pixelcopy_t {
  uint32_t src_x32 = 0;
  int32_t src_y = 0;
  const void* src_data = nullptr;
  uint32_t (*fp_copy)(void*, uint32_t, uint32_t, pixelcopy_t*) = nullptr;
  uint32_t (*fp_skip)(uint32_t, uint32_t, pixelcopy_t*) = nullptr;
};
} }
