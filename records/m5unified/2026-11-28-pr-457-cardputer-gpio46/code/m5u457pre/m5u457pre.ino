// m5stack/M5Unified PR #457 design check.
// Emulate a saved GPIO46 state that is already a push-pull high output before
// M5.begin() (what the PR says a previous run can leave after a software reset),
// then check what begin() does with it.
#include <M5Unified.h>
#include <soc/gpio_reg.h>
#include <soc/io_mux_reg.h>

static void dump46(const char* tag)
{
  uint32_t en1   = REG_READ(GPIO_ENABLE1_REG);
  uint32_t out1  = REG_READ(GPIO_OUT1_REG);
  uint32_t in1   = REG_READ(GPIO_IN1_REG);
  uint32_t pin46 = REG_READ(GPIO_PIN0_REG + 46 * 4);
  uint32_t mux46 = REG_READ(IO_MUX_GPIO46_REG);
  printf("M5U457P %s EN1=%08lx OUT1=%08lx IN1=%08lx PIN46=%08lx MUX46=%08lx"
         " en46=%lu out46=%lu in46=%lu od=%lu ie=%lu pd=%lu pu=%lu board=%d\n",
         tag,
         (unsigned long)en1, (unsigned long)out1, (unsigned long)in1,
         (unsigned long)pin46, (unsigned long)mux46,
         (unsigned long)((en1 >> 14) & 1),
         (unsigned long)((out1 >> 14) & 1),
         (unsigned long)((in1 >> 14) & 1),
         (unsigned long)((pin46 >> 2) & 1),
         (unsigned long)((mux46 >> 9) & 1),
         (unsigned long)((mux46 >> 7) & 1),
         (unsigned long)((mux46 >> 8) & 1),
         (int)M5.getBoard());
}

void setup()
{
  Serial0.begin(115200, SERIAL_8N1, -1, 1);
  delay(100);
  printf("M5U457P boot reset_reason=%d\n", (int)esp_reset_reason());

  // Previous run left GPIO46 as a push-pull high output.
  pinMode(GPIO_NUM_46, OUTPUT);
  digitalWrite(GPIO_NUM_46, HIGH);
  delay(50);
  dump46("pre-begin-high-output");

  auto cfg = M5.config();
  M5.begin(cfg);
  printf("M5U457P ready board=%d\n", (int)M5.getBoard());
  dump46("after-begin");

  M5.Speaker.end();
  M5.Mic.begin();
  printf("M5U457P mic-enabled=%d\n", (int)M5.Mic.isEnabled());
  dump46("after-mic-begin");
  printf("M5U457P done\n");
}

void loop()
{
  delay(1000);
}
