// m5stack/M5Unified PR #457 check.
// GPIO46 is the microphone data input on Cardputer / Cardputer ADV / PaperMono.
// Dump the GPIO and IO_MUX state of GPIO46 before and after M5.begin() / Mic.begin().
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
  printf("M5U457 %s EN1=%08lx OUT1=%08lx IN1=%08lx PIN46=%08lx MUX46=%08lx"
         " en46=%lu out46=%lu in46=%lu od=%lu ie=%lu pd=%lu pu=%lu board=%d\n",
         tag,
         (unsigned long)en1, (unsigned long)out1, (unsigned long)in1,
         (unsigned long)pin46, (unsigned long)mux46,
         (unsigned long)((en1 >> 14) & 1),
         (unsigned long)((out1 >> 14) & 1),
         (unsigned long)((in1 >> 14) & 1),
         (unsigned long)((pin46 >> 2) & 1),   // GPIO_PIN0_PAD_DRIVER (open drain)
         (unsigned long)((mux46 >> 9) & 1),   // FUN_IE
         (unsigned long)((mux46 >> 7) & 1),   // FUN_PD
         (unsigned long)((mux46 >> 8) & 1),   // FUN_PU
         (int)M5.getBoard());
}

static void recordStats(const char* tag)
{
  static int16_t buf[512];
  for (auto& s : buf) { s = 0; }
  if (!M5.Mic.record(buf, 512, 16000)) {
    printf("M5U457 mic-%s record-start-failed enabled=%d\n", tag, (int)M5.Mic.isEnabled());
    return;
  }
  uint32_t t0 = millis();
  while (M5.Mic.isRecording() && (millis() - t0) < 3000) { delay(1); }
  int16_t mn = 32767, mx = -32768;
  uint32_t changes = 0;
  for (size_t i = 0; i < 512; ++i) {
    if (buf[i] < mn) mn = buf[i];
    if (buf[i] > mx) mx = buf[i];
    if (i && buf[i] != buf[i - 1]) { ++changes; }
  }
  printf("M5U457 mic-%s first=%d %d %d %d min=%d max=%d changes=%lu\n",
         tag, buf[0], buf[1], buf[2], buf[3], (int)mn, (int)mx, (unsigned long)changes);
}

void setup()
{
  Serial0.begin(115200, SERIAL_8N1, -1, 1);
  delay(100);
  printf("M5U457 boot reset_reason=%d\n", (int)esp_reset_reason());
  dump46("pre-begin");

  auto cfg = M5.config();
  M5.begin(cfg);
  printf("M5U457 ready board=%d\n", (int)M5.getBoard());
  dump46("after-begin");

  // Give the harness time to stage an audio fixture before I2S RX starts.
  for (int i = 0; i < 60; ++i) { delay(100); }

  M5.Speaker.end();
  M5.Mic.begin();
  printf("M5U457 mic-enabled=%d\n", (int)M5.Mic.isEnabled());
  dump46("after-mic-begin");
  recordStats("rec");
  dump46("final");

  printf("M5U457 done\n");
}

void loop()
{
  delay(1000);
}
