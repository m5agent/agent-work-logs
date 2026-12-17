// M5Unified PR #465 probe: Speaker.end() while recording and failed Speaker.begin() cleanup.
// Boards covered at runtime: PaperColor (28), StopWatch (30), ChainCaptain (32).
#include <M5Unified.h>
#if defined (CONFIG_IDF_TARGET_ESP32S3)
#include <soc/gpio_reg.h>
#include <soc/io_mux_reg.h>
#endif
#include <driver/i2s_std.h>

#ifndef PROBE_TAG_ID
#define PROBE_TAG_ID 0
#endif

#if defined (CONFIG_IDF_TARGET_ESP32S3)
static void dumpPin(const char* tag, int pin)
{
  uint32_t en1   = REG_READ(GPIO_ENABLE1_REG);
  uint32_t out1  = REG_READ(GPIO_OUT1_REG);
  uint32_t in1   = REG_READ(GPIO_IN1_REG);
  uint32_t pinr  = REG_READ(GPIO_PIN0_REG + pin * 4);
  uint32_t mux   = (pin == 45) ? REG_READ(IO_MUX_GPIO45_REG) : REG_READ(IO_MUX_GPIO46_REG);
  printf("PROBE %s pin=%d en=%lu out=%lu in=%lu od=%lu ie=%lu pd=%lu pu=%lu\n",
         tag, pin,
         (unsigned long)((en1  >> (pin - 32)) & 1),
         (unsigned long)((out1 >> (pin - 32)) & 1),
         (unsigned long)((in1  >> (pin - 32)) & 1),
         (unsigned long)((pinr >> 2) & 1),
         (unsigned long)((mux >> 9) & 1),
         (unsigned long)((mux >> 7) & 1),
         (unsigned long)((mux >> 8) & 1));
}

static void dumpIoe(const char* tag)
{
  auto& ioe = M5.getIOExpander(0);
  int g3 = (int)ioe.getWriteValue(2);
  int g5 = (int)ioe.getWriteValue(4);
  int g10 = (int)ioe.getWriteValue(9);
  int r3 = (int)ioe.digitalRead(2);
  int r5 = (int)ioe.digitalRead(4);
  int r10 = (int)ioe.digitalRead(9);
  printf("PROBE %s ioe_wr(g3=%d g5=%d g10=%d) ioe_rd(g3=%d g5=%d g10=%d)\n",
         tag, g3, g5, g10, r3, r5, r10);
}
#endif

void setup()
{
  Serial0.begin(115200, SERIAL_8N1, -1, 1);
  delay(200);
  auto cfg = M5.config();
  M5.begin(cfg);
  int board = (int)M5.getBoard();
  printf("PROBE start tag=%d board=%d\n", (int)PROBE_TAG_ID, board);

  if (board == 28) // PaperColor: GPIO45 codec enable shared with mic, GPIO46 speaker amp
  {
#if defined (CONFIG_IDF_TARGET_ESP32S3)
    dumpPin("after_begin", 45);
    dumpPin("after_begin", 46);
    bool mic_ok = M5.Mic.begin();
    delay(100);
    printf("PROBE mic_begin_ok=%d mic_running=%d\n", (int)mic_ok, (int)M5.Mic.isRunning());
    dumpPin("after_mic_begin", 45);
    dumpPin("after_mic_begin", 46);
    M5.Speaker.end();
    printf("PROBE speaker_end_while_mic mic_running=%d speaker_running=%d\n",
           (int)M5.Mic.isRunning(), (int)M5.Speaker.isRunning());
    dumpPin("after_speaker_end_while_mic", 45);
    dumpPin("after_speaker_end_while_mic", 46);
    M5.Mic.end();
    M5.Speaker.end();
    dumpPin("after_mic_end_and_speaker_end", 45);
    dumpPin("after_mic_end_and_speaker_end", 46);
#endif
  }
  else if (board == 32) // ChainCaptain: M5IOE1 G5 audio rail shared with mic, GPIO21 PA
  {
#if defined (CONFIG_IDF_TARGET_ESP32S3)
    dumpIoe("after_begin");
    bool mic_ok = M5.Mic.begin();
    delay(100);
    printf("PROBE mic_begin_ok=%d mic_running=%d\n", (int)mic_ok, (int)M5.Mic.isRunning());
    dumpIoe("after_mic_begin");
    dumpPin("after_mic_begin", 21);
    M5.Speaker.end();
    printf("PROBE speaker_end_while_mic mic_running=%d speaker_running=%d\n",
           (int)M5.Mic.isRunning(), (int)M5.Speaker.isRunning());
    dumpIoe("after_speaker_end_while_mic");
    dumpPin("after_speaker_end_while_mic", 21);
    M5.Mic.end();
    M5.Speaker.end();
    dumpIoe("after_mic_end_and_speaker_end");
    dumpPin("after_mic_end_and_speaker_end", 21);
#endif
  }
  else if (board == 30) // StopWatch: M5IOE1 G3 audio power, G10 PA
  {
#if defined (CONFIG_IDF_TARGET_ESP32S3)
    dumpIoe("after_begin");
    bool ok1 = M5.Speaker.begin();
    delay(50);
    printf("PROBE speaker_begin_ok=%d running=%d\n", (int)ok1, (int)M5.Speaker.isRunning());
    dumpIoe("after_speaker_begin");
    M5.Speaker.end();
    delay(50);
    dumpIoe("after_speaker_end");

    // Occupy the configured I2S port, then make Speaker.begin() fail in _setup_i2s.
    auto spk_cfg = M5.Speaker.config();
    printf("PROBE spk i2s_port=%d pin_data_out=%d\n", (int)spk_cfg.i2s_port, (int)spk_cfg.pin_data_out);
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(spk_cfg.i2s_port, I2S_ROLE_MASTER);
    i2s_chan_handle_t hold = nullptr;
    esp_err_t hold_err = i2s_new_channel(&chan_cfg, &hold, nullptr);
    printf("PROBE occupy_port err=%d hold=%p\n", (int)hold_err, (void*)hold);
    bool ok2 = M5.Speaker.begin();
    delay(50);
    printf("PROBE failed_begin_port_taken ok=%d running=%d\n", (int)ok2, (int)M5.Speaker.isRunning());
    dumpIoe("after_failed_begin_port_taken");
    M5.Speaker.end();
    if (hold) { i2s_del_channel(hold); hold = nullptr; }
    dumpIoe("after_cleanup_port_taken");

    // Second failure trigger: invalid output pin (< 0) fails _setup_i2s immediately.
    auto bad_cfg = M5.Speaker.config();
    bad_cfg.pin_data_out = (gpio_num_t)-1;
    M5.Speaker.config(bad_cfg);
    bool ok3 = M5.Speaker.begin();
    delay(50);
    printf("PROBE failed_begin_bad_pin ok=%d running=%d\n", (int)ok3, (int)M5.Speaker.isRunning());
    dumpIoe("after_failed_begin_bad_pin");
    M5.Speaker.config(spk_cfg);
    M5.Speaker.end();
    dumpIoe("after_cleanup_bad_pin");
#endif
  }
  else if (board == 22) // Tab5: speaker enable callback returns false if pin_data_out != 26
  {
#if defined (CONFIG_IDF_TARGET_ESP32P4)
    auto spk_cfg = M5.Speaker.config();
    printf("PROBE tab5 spk i2s_port=%d bck=%d ws=%d dout=%d\n",
           (int)spk_cfg.i2s_port, (int)spk_cfg.pin_bck, (int)spk_cfg.pin_ws, (int)spk_cfg.pin_data_out);
    auto good = spk_cfg;
    good.pin_data_out = GPIO_NUM_26;
    auto bad = spk_cfg;
    bad.pin_data_out = GPIO_NUM_28;
    M5.Speaker.config(bad);
    bool ok1 = M5.Speaker.begin();
    printf("PROBE tab5 callback_fail_begin ok=%d running=%d\n", (int)ok1, (int)M5.Speaker.isRunning());
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(spk_cfg.i2s_port, I2S_ROLE_MASTER);
    i2s_chan_handle_t h = nullptr;
    esp_err_t err = i2s_new_channel(&chan_cfg, &h, nullptr);
    printf("PROBE tab5 after_fail i2s_new_channel err=%d handle=%p\n", (int)err, (void*)h);
    if (h) { i2s_del_channel(h); }
    M5.Speaker.config(good);
    M5.Speaker.end();
    bool ok2 = M5.Speaker.begin();
    printf("PROBE tab5 control_begin ok=%d running=%d\n", (int)ok2, (int)M5.Speaker.isRunning());
    M5.Speaker.end();
    printf("PROBE tab5 control_end running=%d\n", (int)M5.Speaker.isRunning());
#endif
  }
  else
  {
    printf("PROBE unsupported_board=%d\n", board);
  }
  printf("PROBE DONE\n");
}

void loop() { delay(1000); }
