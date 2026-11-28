// m5stack/M5Unified PR #458 control: the gpio46_backup.restore() branch used by
// the new StampS3Mini case. Run on an ESP32-S3 profile whose board is already in
// the restore list (StackChan), with a distinctive pre-begin pin state.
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
  printf("M5U458R %s en46=%lu out46=%lu in46=%lu od=%lu ie=%lu pd=%lu pu=%lu board=%d\n",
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
  // Distinctive state that differs from the reset default and from M5Unified's
  // pre-detection output-high hold.
  m5gfx::pinMode(GPIO_NUM_46, m5gfx::pin_mode_t::input_pullup);
  delay(20);
  printf("M5U458R pre-set=input_pullup\n");
  dump46("pre-begin");

  auto cfg = M5.config();
  M5.begin(cfg);
  printf("M5U458R ready board=%d\n", (int)M5.getBoard());
  dump46("after-begin");
  printf("M5U458R done\n");
}

void loop()
{
  delay(1000);
}
