#include <M5Unified.h>
#include <soc/syscon_struct.h>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static void run_case(int pin, const char* name)
{
  m5::Mic_Class mic;
  auto cfg = mic.config();
  cfg.pin_data_in = pin;
  cfg.use_adc = true;
  cfg.sample_rate = 16000;
  cfg.i2s_port = I2S_NUM_0;
  mic.config(cfg);
  SYSCON.saradc_sar1_patt_tab[0] = 0xAAAAAAAA;
  SYSCON.saradc_sar2_patt_tab[0] = 0xAAAAAAAA;
  bool ok = mic.begin();
  printf("PR489 %s pin=%d begin=%d SAR1=%08lx SAR2=%08lx\n", name, pin, ok,
         (unsigned long)SYSCON.saradc_sar1_patt_tab[0],
         (unsigned long)SYSCON.saradc_sar2_patt_tab[0]);
  fflush(stdout);
  mic.end();
}

extern "C" void app_main(void)
{
  printf("PR489_PROBE_BOOT\n");
  fflush(stdout);
  run_case(34, "ADC1_CH6");
  run_case(4, "ADC2_CH0");
  run_case(26, "ADC2_CH9");
  printf("PR489_PROBE_DONE\n");
  fflush(stdout);
  for (;;) { vTaskDelay(pdMS_TO_TICKS(1000)); }
}
