#include <M5Unified.h>
#include <driver/rtc_io.h>
#include <utility/imu/BMI270_Class.hpp>

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  (void)M5.Power.getBatteryVoltage();
  (void)M5.Power.getBatteryLevel();
  (void)M5.Power.getBatteryCurrent();
  (void)M5.Power.getChargeState();
  (void)M5.Power.setBatteryCharge(true);
  (void)M5.Power.setExtOutput(true);
  (void)M5.Power.getExtOutput();
  if (M5.getBoard() == m5::board_t::board_M5Roller72 && M5.Imu.getType() == m5::imu_bmi270) {
    auto* bmi = static_cast<m5::BMI270_Class*>(M5.Imu.getImuInstancePtr(0));
    (void)bmi->setINTPinActiveLogic(false);
    (void)bmi->setMotionInterrupt(true);
    (void)bmi->setMotionInterrupt(false);
  }
  M5.Power.deepSleep(1000000, true);
}

void loop() { M5.update(); }
