#include <M5Unified.h>
#include <utility/imu/BMI270_Class.hpp>

static void dump_regs(const char* tag, m5::BMI270_Class* bmi)
{
  Serial.printf("PROBE %s int_map_data(0x58)=0x%02X int1_io_ctrl(0x53)=0x%02X int1_map_feat(0x56)=0x%02X pwr_conf(0x7C)=0x%02X feat_page=0x%02X\n",
                tag,
                bmi->readRegister8(m5::BMI270_Class::INT_MAP_DATA_ADDR),
                bmi->readRegister8(m5::BMI270_Class::INT1_IO_CTRL_ADDR),
                bmi->readRegister8(m5::BMI270_Class::INT1_MAP_FEAT_ADDR),
                bmi->readRegister8(m5::BMI270_Class::PWR_CONF_ADDR),
                bmi->readRegister8(m5::BMI270_Class::FEAT_PAGE_ADDR));
}

void setup()
{
  Serial.begin(115200);
  delay(200);
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.printf("PROBE begin board=%d imu=%d\n", (int)M5.getBoard(), (int)M5.Imu.getType());
  auto* bmi = static_cast<m5::BMI270_Class*>(M5.Imu.getImuInstancePtr(0));
  if (!bmi) { Serial.println("PROBE no bmi"); Serial.println("PROBE DONE"); return; }
  dump_regs("after_begin", bmi);

  bool ok;
  ok = bmi->setMotionInterrupt(true, 0x100, 0x10);
  Serial.printf("PROBE enable1=%d\n", ok ? 1 : 0);
  dump_regs("after_enable1", bmi);

  ok = bmi->setMotionInterrupt(true, 0x180, 0x20);
  Serial.printf("PROBE enable2_update=%d\n", ok ? 1 : 0);
  dump_regs("after_enable2_update", bmi);

  ok = bmi->setMotionInterrupt(false);
  Serial.printf("PROBE disable1=%d\n", ok ? 1 : 0);
  dump_regs("after_disable1", bmi);

  ok = bmi->setMotionInterrupt(false);
  Serial.printf("PROBE disable2_idempotent=%d\n", ok ? 1 : 0);
  dump_regs("after_disable2", bmi);

  ok = bmi->setMotionInterrupt(true, 0x100, 0x10);
  Serial.printf("PROBE enable3=%d\n", ok ? 1 : 0);
  dump_regs("after_enable3", bmi);
  ok = bmi->setMotionInterrupt(false);
  Serial.printf("PROBE disable3=%d\n", ok ? 1 : 0);
  dump_regs("after_disable3", bmi);

  Serial.println("PROBE DONE");
}

void loop() { delay(1000); }
