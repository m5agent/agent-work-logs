// M5Unified PR #488 probe: ChainCaptain shared ES8311 peer-side preservation.
#include <M5Unified.h>
#include <driver/i2s_std.h>
#include <soc/gpio_reg.h>

#ifndef PROBE_TAG_ID
#define PROBE_TAG_ID 0
#endif

static constexpr uint8_t ES8311_ADDR = 0x18;

static bool readReg(uint8_t reg, uint8_t* out)
{
  return M5.In_I2C.readRegister(ES8311_ADDR, reg, out, 1, 100000);
}

static void dumpState(const char* tag)
{
  static const uint8_t regs[] = { 0x00, 0x01, 0x02, 0x0D, 0x0E, 0x12, 0x13, 0x14, 0x17, 0x1C, 0x32, 0x37 };
  char buf[256];
  int pos = 0;
  for (size_t i = 0; i < sizeof(regs); ++i)
  {
    uint8_t v = 0xEE;
    bool ok = readReg(regs[i], &v);
    pos += snprintf(buf + pos, sizeof(buf) - pos, " %02X=%02X%s", regs[i], v, ok ? "" : "!");
  }
  auto& ioe = M5.getIOExpander(0);
  int g5w = (int)ioe.getWriteValue(4);
  int g5r = (int)ioe.digitalRead(4);
  uint32_t out21 = (REG_READ(GPIO_OUT_REG) >> 21) & 1;
  uint32_t en21  = (REG_READ(GPIO_ENABLE_REG) >> 21) & 1;
  uint32_t in21  = (REG_READ(GPIO_IN_REG) >> 21) & 1;
  printf("PR488 %s regs[%s ] g5w=%d g5r=%d g21out=%lu g21en=%lu g21in=%lu spk=%d mic=%d\n",
         tag, buf, g5w, g5r, (unsigned long)out21, (unsigned long)en21, (unsigned long)in21,
         (int)M5.Speaker.isRunning(), (int)M5.Mic.isRunning());
}

void setup()
{
  Serial0.begin(115200, SERIAL_8N1, -1, 1);
  delay(300);
  auto cfg = M5.config();
  M5.begin(cfg);
  printf("PR488 start tag=%d board=%d\n", (int)PROBE_TAG_ID, (int)M5.getBoard());
  dumpState("initial");

  // 1. Normal Speaker begin/end with no Mic.
  {
    bool ok = M5.Speaker.begin();
    delay(50);
    printf("PR488 s1_spk_begin ok=%d\n", (int)ok);
    dumpState("s1_spk_begin");
    M5.Speaker.end();
    delay(50);
    dumpState("s1_spk_end");
  }

  // 2. Speaker running, then Mic begin/end while Speaker stays active.
  {
    bool ok = M5.Speaker.begin();
    delay(50);
    printf("PR488 s2_spk_begin ok=%d\n", (int)ok);
    dumpState("s2_spk_begin");
    bool mic_ok = M5.Mic.begin();
    delay(100);
    printf("PR488 s2_mic_begin ok=%d mic_run=%d\n", (int)mic_ok, (int)M5.Mic.isRunning());
    dumpState("s2_mic_begin");
    M5.Mic.end();
    delay(50);
    printf("PR488 s2_mic_end spk_run=%d\n", (int)M5.Speaker.isRunning());
    dumpState("s2_mic_end_while_spk");
    M5.Speaker.end();
    delay(50);
    dumpState("s2_spk_end");
  }

  // 3. Mic running, then Speaker begin/end while Mic stays active.
  {
    bool mic_ok = M5.Mic.begin();
    delay(100);
    printf("PR488 s3_mic_begin ok=%d mic_run=%d\n", (int)mic_ok, (int)M5.Mic.isRunning());
    dumpState("s3_mic_begin");
    bool spk_ok = M5.Speaker.begin();
    delay(50);
    printf("PR488 s3_spk_begin ok=%d\n", (int)spk_ok);
    dumpState("s3_spk_begin");
    M5.Speaker.end();
    delay(50);
    printf("PR488 s3_spk_end mic_run=%d\n", (int)M5.Mic.isRunning());
    dumpState("s3_spk_end_while_mic");
    M5.Mic.end();
    delay(50);
    dumpState("s3_mic_end");
  }

  // 4. Mic recording, then Speaker.begin() fails in _setup_i2s (invalid output pin).
  {
    bool mic_ok = M5.Mic.begin();
    delay(100);
    printf("PR488 s4_mic_begin ok=%d mic_run=%d\n", (int)mic_ok, (int)M5.Mic.isRunning());
    dumpState("s4_mic_begin");
    auto saved = M5.Speaker.config();
    auto bad = saved;
    bad.pin_data_out = (gpio_num_t)-1;
    M5.Speaker.config(bad);
    bool spk_ok = M5.Speaker.begin();
    delay(50);
    printf("PR488 s4_spk_begin_fail_pin ok=%d spk_run=%d mic_run=%d\n",
           (int)spk_ok, (int)M5.Speaker.isRunning(), (int)M5.Mic.isRunning());
    dumpState("s4_spk_fail_badpin");
    M5.Speaker.config(saved);
    M5.Speaker.end();
    delay(20);
    M5.Mic.end();
    delay(50);
    dumpState("s4_cleanup");
  }

  // 5. Mic recording, then Speaker.begin() fails because I2S0 is occupied.
  {
    bool mic_ok = M5.Mic.begin();
    delay(100);
    printf("PR488 s5_mic_begin ok=%d mic_run=%d\n", (int)mic_ok, (int)M5.Mic.isRunning());
    dumpState("s5_mic_begin");
    auto scfg = M5.Speaker.config();
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(scfg.i2s_port, I2S_ROLE_MASTER);
    i2s_chan_handle_t hold = nullptr;
    esp_err_t herr = i2s_new_channel(&chan_cfg, &hold, nullptr);
    printf("PR488 s5_occupy_port port=%d err=%d\n", (int)scfg.i2s_port, (int)herr);
    bool spk_ok = M5.Speaker.begin();
    delay(50);
    printf("PR488 s5_spk_begin_fail_port ok=%d spk_run=%d mic_run=%d\n",
           (int)spk_ok, (int)M5.Speaker.isRunning(), (int)M5.Mic.isRunning());
    dumpState("s5_spk_fail_port");
    if (hold) { i2s_del_channel(hold); hold = nullptr; }
    M5.Speaker.end();
    M5.Mic.end();
    delay(50);
    dumpState("s5_cleanup");
  }

  printf("PR488 DONE tag=%d\n", (int)PROBE_TAG_ID);
}

void loop() { delay(1000); }
