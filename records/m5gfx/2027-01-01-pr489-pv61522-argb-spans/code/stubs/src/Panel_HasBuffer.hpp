#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <climits>
#include <algorithm>
#include <atomic>
#include "lgfx_base_stub.hpp"
#include "Bus.hpp"
#include "../platforms/common.hpp"
namespace lgfx { inline namespace v1 {
struct Panel_Device {
  virtual ~Panel_Device() {}
  bool init(bool) { return true; }
  bool _auto_display = false;
  bool beginTransaction() { return true; }
  virtual void endTransaction() {}
};
struct Panel_HasBuffer : public Panel_Device {
  struct cfg_t {
    int panel_width = 0;
    int panel_height = 0;
    int offset_rotation = 0;
    int pin_cs = 0;
    int pin_busy = 0;
    int pin_rst = 0;
  } _cfg;
  uint8_t* _buf = nullptr;
  uint16_t _width = 0, _height = 0;
  int _rotation = 0;
  int _internal_rotation = 0;
  color_depth_t _write_depth = rgb565_2Byte;
  color_depth_t _read_depth = rgb565_2Byte;
  epd_mode_t _epd_mode = (epd_mode_t)0;
  int32_t _xpos = 0, _ypos = 0, _xs = 0, _ys = 0, _xe = 0, _ye = 0;
  bool _invert = false;
  Bus* _bus = nullptr;
  virtual ~Panel_HasBuffer() { if (_buf) heap_free(_buf); }
  void setEpdMode(epd_mode_t m) { if (_epd_mode && m) _epd_mode = m; }
  epd_mode_t getEpdMode() const { return _epd_mode; }
  virtual bool init(bool use_reset) { return Panel_Device::init(use_reset); }
  virtual color_depth_t setColorDepth(color_depth_t d) { return _write_depth = _read_depth = d; }
  virtual void setRotation(uint_fast8_t r) {
    r &= 7;
    _rotation = r;
    _internal_rotation = ((r + _cfg.offset_rotation) & 3) | ((r & 4) ^ (_cfg.offset_rotation & 4));
    _width = _cfg.panel_width;
    _height = _cfg.panel_height;
    if (_internal_rotation & 1) std::swap(_width, _height);
  }
  void setWindow(uint_fast16_t xs, uint_fast16_t ys, uint_fast16_t xe, uint_fast16_t ye) {
    _xpos = xs; _ypos = ys; _xs = xs; _ys = ys; _xe = xe; _ye = ye;
  }
  virtual void beginTransaction() {}
  virtual void endTransaction() {}
  virtual void setInvert(bool v) { _invert = v; }
  virtual void setSleep(bool) {}
  virtual void setPowerSave(bool) {}
  virtual void waitDisplay() {}
  virtual bool displayBusy() { return false; }
  virtual void display(uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t) {}
  virtual void writeFillRectPreclipped(uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t, uint32_t) {}
  virtual void writeImage(uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t, pixelcopy_t*, bool) {}
  virtual void writePixels(pixelcopy_t*, uint32_t, bool) {}
  virtual void writeImageARGB(uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t, pixelcopy_t*) {}
  virtual void copyRect(uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t) {}
  virtual void readRect(uint_fast16_t, uint_fast16_t, uint_fast16_t, uint_fast16_t, void*, pixelcopy_t*) {}
  virtual uint32_t readCommand(uint_fast16_t, uint_fast8_t, uint_fast8_t) { return 0; }
  virtual uint32_t readData(uint_fast8_t, uint_fast8_t) { return 0; }
  virtual size_t _get_buffer_length() const = 0;
  void _rotate_pos(uint_fast16_t& x, uint_fast16_t& y) {
    uint_fast8_t r = _internal_rotation;
    if (r) {
      if (r & 1) { std::swap(x, y); }
      uint_fast8_t rb = 1 << r;
      if (rb & 0b11000110) { x = _cfg.panel_width - 1 - x; }
      if (rb & 0b10011100) { y = _cfg.panel_height - 1 - y; }
    }
  }
  void _rotate_pos(uint_fast16_t& xs, uint_fast16_t& ys, uint_fast16_t& xe, uint_fast16_t& ye) {
    uint_fast8_t r = _internal_rotation;
    if (r) {
      if (r & 1) { std::swap(xs, ys); std::swap(xe, ye); }
      uint_fast8_t rb = 1 << r;
      if (rb & 0b11000110) { std::swap(xs, xe); xs = _cfg.panel_width - 1 - xs; xe = _cfg.panel_width - 1 - xe; }
      if (rb & 0b10011100) { std::swap(ys, ye); ys = _cfg.panel_height - 1 - ys; ye = _cfg.panel_height - 1 - ye; }
    }
  }
};
} }
