// m5stack/M5Unified PR #458 control: the released GPIO46 keeps its output latch
// high, so replaying the pre-PR callback order (pinMode output first) must drive
// the speaker amplifier enable high before it can be driven low.
#include <M5Unified.h>
#include <soc/gpio_reg.h>
#include <soc/io_mux_reg.h>

static void dump46(const char* tag)
{
  uint32_t en1  = REG_READ(GPIO_ENABLE1_REG);
  uint32_t out1 = REG_READ(GPIO_OUT1_REG);
  uint32_t in1  = REG_READ(GPIO_IN1_REG);
  uint32_t pinr = REG_READ(GPIO_PIN0_REG + 46 * 4);
  uint32_t mux  = REG_READ(IO_MUX_GPIO46_REG);
  int board = (int)M5.getBoard();
  printf("M5U458O %s en46=%lu out46=%lu in46=%lu od=%lu ie=%lu pd=%lu pu=%lu board=%d\n",
         tag,
         (unsigned long)((en1  >> 14) & 1),
         (unsigned long)((out1 >> 14) & 1),
         (unsigned long)((in1  >> 14) & 1),
         (unsigned long)((pinr >> 2) & 1),
         (unsigned long)((mux >> 9) & 1),
         (unsigned long)((mux >> 7) & 1),
         (unsigned long)((mux >> 8) & 1),
         board);
}

void setup()
{
  Serial0.begin(115200, SERIAL_8N1, -1, 1);
  delay(100);
  auto cfg = M5.config();
  M5.begin(cfg);
  printf("M5U458O ready board=%d\n", (int)M5.getBoard());
  dump46("after-begin");

  // Pre-PR callback step 1: switch to output while the latch is high.
  m5gfx::pinMode(GPIO_NUM_46, m5gfx::pin_mode_t::output);
  dump46("old-order-output-enable");

  // Pre-PR callback step 2: drive low.
  m5gfx::gpio_lo(GPIO_NUM_46);
  dump46("old-order-drive-low");

  printf("M5U458O done\n");
}

void loop()
{
  delay(1000);
}
