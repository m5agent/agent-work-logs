#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

#include "utility/I2C_Class.hpp"
#include "utility/power/AXP2101_Class.hpp"
#include "utility/power/AXP192_Class.hpp"
#include "utility/power/INA226_Class.hpp"

namespace {
struct MockBus {
  bool fail = false;
  std::map<uint8_t, std::vector<uint8_t>> regs;
  int reads = 0;
};
MockBus g_bus;

void set_reg(uint8_t reg, std::vector<uint8_t> bytes) { g_bus.regs[reg] = std::move(bytes); }
}

namespace m5 {
I2C_Class In_I2C;
I2C_Class Ex_I2C;

bool I2C_Class::readRegister(std::uint8_t, std::uint8_t reg, std::uint8_t* result, std::size_t length, std::uint32_t) const
{
  ++g_bus.reads;
  if (g_bus.fail) { return false; }
  auto it = g_bus.regs.find(reg);
  if (it == g_bus.regs.end() || it->second.size() < length) { return false; }
  std::memcpy(result, it->second.data(), length);
  return true;
}
bool I2C_Class::writeRegister(std::uint8_t, std::uint8_t, const std::uint8_t*, std::size_t, std::uint32_t) const { return !g_bus.fail; }
bool I2C_Class::writeRegister8(std::uint8_t, std::uint8_t, std::uint8_t, std::uint32_t) const { return !g_bus.fail; }
std::uint8_t I2C_Class::readRegister8(std::uint8_t, std::uint8_t reg, std::uint32_t) const
{
  ++g_bus.reads;
  if (g_bus.fail) { return 0; }
  auto it = g_bus.regs.find(reg);
  return (it == g_bus.regs.end() || it->second.empty()) ? 0 : it->second[0];
}
bool I2C_Class::bitOn(std::uint8_t, std::uint8_t, std::uint8_t, std::uint32_t) const { return !g_bus.fail; }
bool I2C_Class::bitOff(std::uint8_t, std::uint8_t, std::uint8_t, std::uint32_t) const { return !g_bus.fail; }
bool I2C_Class::read(std::uint8_t*, std::size_t, bool) const { return !g_bus.fail; }
bool I2C_Class::write(const std::uint8_t*, std::size_t) const { return !g_bus.fail; }
bool I2C_Class::write(std::uint8_t) const { return !g_bus.fail; }
bool I2C_Class::start(std::uint8_t, bool, std::uint32_t) const { return !g_bus.fail; }
bool I2C_Class::restart(std::uint8_t, bool, std::uint32_t) const { return !g_bus.fail; }
bool I2C_Class::stop(void) const { return !g_bus.fail; }
bool I2C_Class::begin(void) { return true; }
bool I2C_Class::begin(i2c_port_t, int, int) { return true; }
void I2C_Class::setPort(i2c_port_t, int, int) {}
bool I2C_Class::release(void) const { return true; }
void I2C_Class::scanID(bool*, std::uint32_t) const {}
bool I2C_Class::scanID(uint8_t, std::uint32_t) const { return false; }
bool I2C_Device::writeRegister8Array(const std::uint8_t*, std::size_t) const { return true; }
}

static int g_fail = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); ++g_fail; } } while (0)

int main()
{
  m5::AXP2101_Class axp2101;
  m5::AXP192_Class axp192;
  m5::INA226_Class ina226;

  // AXP2101 0xA4: valid, boundary, out-of-range, I2C failure
  for (int v : {0, 57, 100}) {
    g_bus.fail = false; set_reg(0xA4, { (uint8_t)v });
    CHECK(axp2101.getBatteryLevel() == v);
  }
  for (int v : {101, 127, 128, 255}) {
    g_bus.fail = false; set_reg(0xA4, { (uint8_t)v });
    CHECK(axp2101.getBatteryLevel() == -1);
  }
  g_bus.fail = true;
  CHECK(axp2101.getBatteryLevel() == -1);
  g_bus.fail = false;

  // AXP192 readBatteryVoltage: matches legacy getBatteryVoltage bytes, fails cleanly
  {
    // 4.000 V => 4000 mV / 1.1 mV = 3636 = 0xE34
    set_reg(0x78, { 0xE3, 0x04 });
    float v = 0.0f;
    CHECK(axp192.readBatteryVoltage(&v));
    CHECK(std::fabs(v - 3636 * 1.1f / 1000.0f) < 1e-5f);
    CHECK(std::fabs(axp192.getBatteryVoltage() - v) < 1e-6f);

    float sentinel = 12.5f;
    CHECK(!axp192.readBatteryVoltage(nullptr));
    g_bus.fail = true;
    CHECK(!axp192.readBatteryVoltage(&sentinel));
    CHECK(sentinel == 12.5f);
    CHECK(axp192.getBatteryVoltage() == 0.0f);
    g_bus.fail = false;
  }

  // INA226: requires begin()/_init, matches legacy scaling, failures leave output untouched
  {
    set_reg(0x02, { 0x25, 0x80 }); // 9600 * 1.25 mV = 12.000 V
    float v = 9.0f;
    // no begin() -> !_init -> false
    CHECK(!ina226.readBusVoltage(&v));
    CHECK(v == 9.0f);
    set_reg(0xFF, { 0x22, 0x60 });
    CHECK(ina226.begin());
    CHECK(ina226.readBusVoltage(&v));
    CHECK(std::fabs(v - 12.0f) < 1e-5f);
    CHECK(std::fabs(ina226.getBusVoltage() - v) < 1e-6f);
    float sentinel = 3.25f;
    CHECK(!ina226.readBusVoltage(nullptr));
    g_bus.fail = true;
    CHECK(!ina226.readBusVoltage(&sentinel));
    CHECK(sentinel == 3.25f);
    g_bus.fail = false;
  }

  std::printf("%s (%d failures)\n", g_fail ? "FAILED" : "PASS", g_fail);
  return g_fail ? 1 : 0;
}
