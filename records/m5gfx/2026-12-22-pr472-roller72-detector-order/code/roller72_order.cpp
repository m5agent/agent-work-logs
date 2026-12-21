#define CONFIG_IDF_TARGET_ESP32S3 1
#define CONFIG_IDF_TARGET "esp32s3"
#include <cassert>
#include <cstdio>
#include "support/runtime.hpp"
#include "support/probes.hpp"
#include "board_detect/m5/esp32s3.inl"
#include "support/display_backend.hpp"
using namespace m5gfx::board_detect;
using namespace m5gfx::board_detect::m5;

static unsigned dial_spi_calls, roller_spi_calls;

int main() {
  host_hardware::reset();
  host_probes::reset();
  static int cur_sda = -1, cur_scl = -1;
  host_probes::pulls = [](std::uint64_t, std::uint32_t) { return pin_pull_result_t{}; };
  host_probes::expected_i2c = [&](int sda, int scl, std::uint8_t) { cur_sda = sda; cur_scl = scl; };
  host_hardware::wire = [&](int addr, int reg, std::uint8_t* data, std::size_t len, bool write) -> bool {
    assert(!write);
    if (cur_sda != 1 || cur_scl != 2) return false;
    if (reg < 0) return true;
    if (addr == 0x40 || addr == 0x41) {
      if (reg != 0 || len != 2) return false;
      data[0] = 0x41; data[1] = 0x27; return true;
    }
    if (addr == 0x68) {
      if (reg != 0 || len != 1) return false;
      data[0] = 0x24; return true;
    }
    return false;
  };
  host_probes::spi = [](int sclk, int mosi, int miso, int dc, int cs, std::uint8_t cmd) -> std::uint32_t {
    if (sclk == 6 && mosi == 5 && dc == 4 && cs == 7) { ++dial_spi_calls; return 0; }
    if (sclk == 39 && mosi == 40 && miso == 40 && dc == 41 && cs == 38) {
      ++roller_spi_calls;
      assert(cmd == specs::roller72::probe_st7789v2::cmd);
      return specs::roller72::probe_st7789v2::values[0];
    }
    return 0;
  };
  detection_transaction_t transaction(pins(wiring::detection::unconditional_pins),
                                      pins(wiring::detection::opi_pins), true);
  assert(transaction.valid());
  probe_ctx_t ctx;
  ctx.transaction = &transaction;
  ctx.probe_port = -1;
  board_result_t result = detect_board(esp32s3_detectors_qfn56, lgfx::board_M5Roller72, ctx);
  std::printf("board=%u dial_spi_probes=%u roller72_spi_probes=%u family_identified=%d\n",
    unsigned(result.def ? result.def->id : 0), dial_spi_calls, roller_spi_calls, int(ctx.family_identified));
  return (result.def && result.def->id == 37 && dial_spi_calls == 0 && roller_spi_calls == 1) ? 0 : 1;
}
