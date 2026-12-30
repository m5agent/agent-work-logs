#pragma once
#include <cstddef>
#include <cstdint>
namespace lgfx { inline namespace v1 {
struct Bus {
  uint32_t clk = 0;
  void beginTransaction() {}
  void endTransaction() {}
  void writeBytes(const uint8_t*, size_t, bool, bool) {}
  void wait() {}
  void beginRead() {}
  bool readBytes(uint8_t*, size_t, bool) { return true; }
  void endRead() {}
  void writeCommand(uint8_t, uint8_t) {}
  void setClock(uint32_t c) { clk = c; }
  uint32_t getClock() { return clk; }
};
} }
