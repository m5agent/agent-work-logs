#include <cstdint>
#include <cstdio>
#include <cmath>
#include <cstddef>
#include <limits>

static std::int32_t convert(float mv)
{
#ifdef USE_BASE
#include "base_conv.inc"
#else
#include "head_conv.inc"
#endif
}

int main()
{
  const double vals[] = {
    -1000, -0.5, 0, 1, 3200, 3299.9, 3300, 3300.1, 3400, 3450, 3499, 3499.99,
    3500, 3500.99, 3550, 3588, 3599.99, 3600, 3600.5, 3650, 3700, 3800, 3900,
    3999.9, 4000, 4099, 4099.99, 4100, 4100.1, 4150, 4200, 5000
  };
  for (double d : vals) {
    std::printf("F %.2f -> %d\n", d, convert(static_cast<float>(d)));
  }
  const float special[] = {
    std::numeric_limits<float>::quiet_NaN(),
    -std::numeric_limits<float>::infinity(),
    std::numeric_limits<float>::infinity()
  };
  const char* names[] = {"NaN", "-Inf", "+Inf"};
  for (int i = 0; i < 3; ++i) {
    std::printf("S %s -> %d\n", names[i], convert(special[i]));
  }
  // Monotonicity + range sweep -1000..5000 mV at 0.5 mV; also check head expected table.
  int prev = convert(-1000.0f);
  int mono_fail = 0, range_fail = 0;
  for (int k = -2000; k <= 10000; ++k) {
    float mv = k * 0.5f;
    int v = convert(mv);
    if (v < prev) { if (mono_fail < 5) std::printf("MONO_FAIL %.1f prev=%d cur=%d\n", mv, prev, v); ++mono_fail; }
    if (v < 0 || v > 100) { if (range_fail < 5) std::printf("RANGE_FAIL %.1f -> %d\n", mv, v); ++range_fail; }
    prev = v;
  }
  std::printf("SWEEP mono_fail=%d range_fail=%d\n", mono_fail, range_fail);
  return 0;
}
