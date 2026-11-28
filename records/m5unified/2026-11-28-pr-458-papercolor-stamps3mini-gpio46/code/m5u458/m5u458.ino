// m5stack/M5Unified PR #458 check.
// PaperColor: GPIO46 = AW8737A /SHDN (speaker amplifier enable), GPIO45 = codec enable.
// Dump GPIO45/46 pin state around M5.begin(), Speaker.end() (before playback),
// Speaker.begin(), tone and end.
#include <M5Unified.h>
#include <soc/gpio_reg.h>
#include <soc/io_mux_reg.h>

static void dumpPin(const char* tag, int pin)
{
  uint32_t en1   = REG_READ(GPIO_ENABLE1_REG);
  uint32_t out1  = REG_READ(GPIO_OUT1_REG);
  uint32_t in1   = REG_READ(GPIO_IN1_REG);
  uint32_t pinr  = REG_READ(GPIO_PIN0_REG + pin * 4);
  uint32_t mux   = (pin == 45) ? REG_READ(IO_MUX_GPIO45_REG) : REG_READ(IO_MUX_GPIO46_REG);
  int board = (int)M5.getBoard();
  printf("M5U458 %s pin=%d en=%lu out=%lu in=%lu od=%lu ie=%lu pd=%lu pu=%lu board=%d\n",
         tag, pin,
         (unsigned long)((en1  >> (pin - 32)) & 1),
         (unsigned long)((out1 >> (pin - 32)) & 1),
         (unsigned long)((in1  >> (pin - 32)) & 1),
         (unsigned long)((pinr >> 2) & 1),   // GPIO_PIN0_PAD_DRIVER (open drain)
         (unsigned long)((mux >> 9) & 1),    // FUN_IE
         (unsigned long)((mux >> 7) & 1),    // FUN_PD
         (unsigned long)((mux >> 8) & 1),    // FUN_PU
         board);
}

static void dumpBoth(const char* tag)
{
  dumpPin(tag, 45);
  dumpPin(tag, 46);
}

void setup()
{
  Serial0.begin(115200, SERIAL_8N1, -1, 1);
  delay(100);
  printf("M5U458 boot reset_reason=%d\n", (int)esp_reset_reason());
  dumpBoth("pre-begin");

  auto cfg = M5.config();
  M5.begin(cfg);
  printf("M5U458 ready board=%d\n", (int)M5.getBoard());
  dumpBoth("after-begin");

  // Path from the Microphone example: stop the speaker before any playback.
  M5.Speaker.end();
  dumpBoth("after-speaker-end-before-playback");

  M5.Speaker.begin();
  dumpBoth("after-speaker-begin");

  M5.Speaker.tone(440, 200);
  delay(100);
  dumpBoth("during-tone");

  printf("M5U458 done\n");
}

void loop()
{
  delay(1000);
}
