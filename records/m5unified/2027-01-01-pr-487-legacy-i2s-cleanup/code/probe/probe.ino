// M5Unified #487 probe: legacy ESP-IDF 4.x I2S driver cleanup on setup failure.
#include <M5Unified.h>
#include <driver/i2s.h>

#ifndef PROBE_TAG_ID
#define PROBE_TAG_ID 0
#endif

static const char* err_name(esp_err_t e)
{
  switch (e) {
    case ESP_OK: return "ESP_OK";
    case ESP_ERR_INVALID_ARG: return "ESP_ERR_INVALID_ARG";
    case ESP_ERR_INVALID_STATE: return "ESP_ERR_INVALID_STATE";
    case ESP_FAIL: return "ESP_FAIL";
    default: return "OTHER";
  }
}

static void probe_uninstall(const char* tag, i2s_port_t port)
{
  esp_err_t e = i2s_driver_uninstall(port);
  Serial.printf("PROBE %s port=%d uninstall_after_fail err=%d(%s)\n",
                tag, (int)port, (int)e, err_name(e));
}

void setup()
{
  Serial.begin(115200);
  delay(300);
  auto m5cfg = M5.config();
  M5.begin(m5cfg);
  Serial.printf("PROBE start tag=%d board=%d i2s_std_header=%d\n",
                (int)PROBE_TAG_ID, (int)M5.getBoard(),
#if __has_include(<driver/i2s_std.h>)
                1
#else
                0
#endif
  );

  // 1. Speaker: valid driver install, then i2s_set_pin fails on an invalid pin.
  auto spk_ok_cfg = M5.Speaker.config();
  {
    auto cfg = spk_ok_cfg;
    cfg.pin_data_out = 45; // invalid GPIO on classic ESP32
    M5.Speaker.config(cfg);
    bool ok = M5.Speaker.begin();
    Serial.printf("PROBE speaker_invalid_pin begin_ok=%d running=%d\n",
                  (int)ok, (int)M5.Speaker.isRunning());
    probe_uninstall("speaker_invalid_pin", cfg.i2s_port);
    M5.Speaker.end();
    M5.Speaker.config(spk_ok_cfg);
  }
  {
    bool ok = M5.Speaker.begin();
    Serial.printf("PROBE speaker_valid_after_fail begin_ok=%d running=%d\n",
                  (int)ok, (int)M5.Speaker.isRunning());
    M5.Speaker.end();
  }

  // 2. Mic: valid driver install, then i2s_set_pin fails on an invalid pin.
  auto mic_ok_cfg = M5.Mic.config();
  {
    auto cfg = mic_ok_cfg;
    cfg.pin_bck = 22;
    cfg.pin_ws = 21;
    cfg.pin_data_in = 45; // invalid GPIO on classic ESP32
    cfg.use_adc = false;
    cfg.i2s_port = I2S_NUM_0;
    M5.Mic.config(cfg);
    bool ok = M5.Mic.begin();
    Serial.printf("PROBE mic_invalid_pin begin_ok=%d running=%d\n",
                  (int)ok, (int)M5.Mic.isRunning());
    probe_uninstall("mic_invalid_pin", cfg.i2s_port);
    M5.Mic.end();
    M5.Mic.config(mic_ok_cfg);
  }

  // 3. Mic: use_adc on a non-zero I2S port must be rejected before installing.
  {
    auto cfg = mic_ok_cfg;
    cfg.pin_bck = 22;
    cfg.pin_ws = 21;
    cfg.pin_data_in = 36;
    cfg.use_adc = true;
    cfg.i2s_port = I2S_NUM_1;
    M5.Mic.config(cfg);
    bool ok = M5.Mic.begin();
    Serial.printf("PROBE mic_adc_port1 begin_ok=%d running=%d\n",
                  (int)ok, (int)M5.Mic.isRunning());
    probe_uninstall("mic_adc_port1", cfg.i2s_port);
    M5.Mic.end();
    M5.Mic.config(mic_ok_cfg);
  }

  // 4. Valid Mic begin/end after the failures.
  {
    bool ok = M5.Mic.begin();
    Serial.printf("PROBE mic_valid_after_fail begin_ok=%d running=%d\n",
                  (int)ok, (int)M5.Mic.isRunning());
    M5.Mic.end();
  }

  Serial.printf("PROBE DONE tag=%d\n", (int)PROBE_TAG_ID);
}

void loop() { delay(1000); }
