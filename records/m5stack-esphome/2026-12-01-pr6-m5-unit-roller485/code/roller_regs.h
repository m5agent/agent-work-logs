#pragma once

#include "esphome/components/i2c/i2c_bus.h"
#include "esphome/core/log.h"

// Probe-only helper: read back the registers the component wrote, over the same
// guest I2C bus, so the serial log shows the actual unit-side bytes.
inline void dump_roller_regs(esphome::i2c::I2CBus *bus, const char *tag) {
  uint8_t reg;
  uint8_t b[4];

  reg = 0x00;
  if (bus->write_readv(0x64, &reg, 1, b, 4) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s 00..03 %02X %02X %02X %02X", tag, b[0], b[1], b[2], b[3]);
  reg = 0x0C;
  if (bus->write_readv(0x64, &reg, 1, b, 4) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s 0C..0F %02X %02X %02X %02X", tag, b[0], b[1], b[2], b[3]);
  reg = 0x10;
  if (bus->write_readv(0x64, &reg, 1, b, 3) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s 10..12 %02X %02X %02X", tag, b[0], b[1], b[2]);
  reg = 0x20;
  if (bus->write_readv(0x64, &reg, 1, b, 4) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s 20..23 %02X %02X %02X %02X", tag, b[0], b[1], b[2], b[3]);
  reg = 0x30;
  if (bus->write_readv(0x64, &reg, 1, b, 4) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s 30..33 %02X %02X %02X %02X", tag, b[0], b[1], b[2], b[3]);
  reg = 0x40;
  if (bus->write_readv(0x64, &reg, 1, b, 4) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s 40..43 %02X %02X %02X %02X", tag, b[0], b[1], b[2], b[3]);
  reg = 0x50;
  if (bus->write_readv(0x64, &reg, 1, b, 4) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s 50..53 %02X %02X %02X %02X", tag, b[0], b[1], b[2], b[3]);
  reg = 0x80;
  if (bus->write_readv(0x64, &reg, 1, b, 4) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s 80..83 %02X %02X %02X %02X", tag, b[0], b[1], b[2], b[3]);
  reg = 0xC0;
  if (bus->write_readv(0x64, &reg, 1, b, 4) == esphome::i2c::ERROR_OK)
    ESP_LOGI("raw", "%s C0..C3 %02X %02X %02X %02X", tag, b[0], b[1], b[2], b[3]);
}
