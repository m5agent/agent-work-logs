#include <M5Unified.h>

static void print_line(const char* tag, int32_t value)
{
  Serial.printf("PR486PROBE %s=%ld\n", tag, (long)value);
  Serial.flush();
}

void setup()
{
  Serial.begin(115200);
  delay(100);
  auto cfg = M5.config();
  M5.begin(cfg);
  delay(200);
  Serial.printf("PR486PROBE start board=%d pmic=%d\n", (int)M5.getBoard(), (int)M5.Power.getType());
  Serial.flush();

#if defined(CONFIG_IDF_TARGET_ESP32)
  print_line("power_level_normal", M5.Power.getBatteryLevel());
  print_line("axp2101_level_normal", M5.Power.Axp2101.getBatteryLevel());
  if (M5.Power.getType() == m5::Power_Class::pmic_t::pmic_axp2101) {
    uint8_t orig = 0;
    bool orig_ok = M5.Power.Axp2101.readRegister(0xA4, &orig, 1);
    bool wr_ok = M5.Power.Axp2101.writeRegister8(0xA4, 150);
    uint8_t after = 0;
    bool after_ok = M5.Power.Axp2101.readRegister(0xA4, &after, 1);
    Serial.printf("PR486PROBE axp2101_a4 orig_ok=%d orig=%u wr_ok=%d after_ok=%d after=%u\n",
                  (int)orig_ok, (unsigned)orig, (int)wr_ok, (int)after_ok, (unsigned)after);
    print_line("axp2101_level_oor150", M5.Power.Axp2101.getBatteryLevel());
    if (wr_ok && orig_ok) { M5.Power.Axp2101.writeRegister8(0xA4, orig); }
    print_line("axp2101_level_restored", M5.Power.Axp2101.getBatteryLevel());
  }
  float axp192_v = -99.0f;
  bool axp192_ok = M5.Power.Axp192.readBatteryVoltage(&axp192_v);
  Serial.printf("PR486PROBE axp192_normal_ok=%d axp192_v_mv=%ld\n", (int)axp192_ok, (long)(axp192_v * 1000.0f));
  Serial.flush();

  M5.Power.Axp2101.setAddress(0x7F);
  print_line("axp2101_level_i2cfail", M5.Power.Axp2101.getBatteryLevel());
  print_line("power_level_i2cfail", M5.Power.getBatteryLevel());
  bool ext_ok = M5.Power.setExtOutput(true);
  print_line("setExtOutput_i2cfail_ret", ext_ok ? 1 : 0);
  M5.Power.Axp2101.setAddress(0x34);

  M5.Power.Axp192.setAddress(0x7F);
  if (M5.Power.getType() == m5::Power_Class::pmic_t::pmic_axp192) {
    print_line("power_level_axp192_i2cfail", M5.Power.getBatteryLevel());
    bool ext_ok2 = M5.Power.setExtOutput(true);
    print_line("setExtOutput_axp192_i2cfail_ret", ext_ok2 ? 1 : 0);
  }
  float sentinel = 12.5f;
  bool read_ok = M5.Power.Axp192.readBatteryVoltage(&sentinel);
  Serial.printf("PR486PROBE axp192_fail_ok=%d sentinel_mv=%ld\n", (int)read_ok, (long)(sentinel * 1000.0f));
  float sentinel2 = 12.5f;
  bool null_ok = M5.Power.Axp192.readBatteryVoltage(nullptr);
  Serial.printf("PR486PROBE axp192_null_ok=%d sentinel2_mv=%ld\n", (int)null_ok, (long)(sentinel2 * 1000.0f));
  M5.Power.Axp192.setAddress(0x34);
#elif defined(CONFIG_IDF_TARGET_ESP32P4)
  print_line("power_level_normal", M5.Power.getBatteryLevel());
  print_line("axp2101_level_normal", 0);
  float v = -99.0f;
  bool ok = M5.Power.Ina226.readBusVoltage(&v);
  Serial.printf("PR486PROBE ina226_normal_ok=%d bus_mv=%ld\n", (int)ok, (long)(v * 1000.0f));
  M5.Power.Ina226.setAddress(0x7F);
  print_line("power_level_i2cfail", M5.Power.getBatteryLevel());
  float sentinel = 3.25f;
  bool fail_ok = M5.Power.Ina226.readBusVoltage(&sentinel);
  Serial.printf("PR486PROBE ina226_fail_ok=%d sentinel_mv=%ld\n", (int)fail_ok, (long)(sentinel * 1000.0f));
  M5.Power.Ina226.setAddress(0x41);
#endif
  Serial.flush();
  Serial.printf("PR486PROBE ready\n");
  Serial.flush();
}

void loop()
{
  delay(500);
#if defined(CONFIG_IDF_TARGET_ESP32P4)
  static uint32_t last = 0;
  if (millis() - last > 1000) {
    last = millis();
    int32_t lvl = M5.Power.getBatteryLevel();
    float mv = M5.Power.getBatteryVoltage();
    Serial.printf("PR486PROBE poll level=%ld mv=%ld\n", (long)lvl, (long)mv);
    Serial.flush();
  }
#endif
}
