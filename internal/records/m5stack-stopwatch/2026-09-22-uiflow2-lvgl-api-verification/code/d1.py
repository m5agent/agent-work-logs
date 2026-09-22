import M5
from M5 import *
import time
print("D1_START")
M5.begin()
out=[]
def R(k, fn):
    try:
        v = fn(); out.append((k, "OK" if v is None else "OK:"+str(v)))
    except Exception as e:
        out.append((k, "FAIL "+repr(e)))
# Decisive RTC init order test
from hardware import RTC
rtc = RTC()
R("rtc_datetime_raw", lambda: rtc.datetime())
R("rtc_local_raw", lambda: rtc.local_datetime())
R("rtc_init_1_2_3_4_5_6", lambda: rtc.init((2026, 1, 2, 3, 4, 5, 6, 0)))
print("D1_RTC_AFTER_INIT", rtc.local_datetime())
R("rtc_init_restore", lambda: rtc.init((2026, 9, 22, 10, 30, 0, 2, 0)))
print("D1_RTC_RESTORED", rtc.local_datetime())
# Power
R("pwr_type_type", lambda: type(M5.Power.getType()).__name__)
R("pwr_type_val", lambda: M5.Power.getType())
R("pwr_batt_level", lambda: M5.Power.getBatteryLevel())
R("pwr_batt_mv", lambda: M5.Power.getBatteryVoltage())
R("pwr_batt_ma", lambda: M5.Power.getBatteryCurrent())
R("pwr_vbus_mv", lambda: M5.Power.getVBUSVoltage())
R("pwr_ext_v", lambda: M5.Power.getExtVoltage(M5.Power.PORT.A))
R("pwr_ext_i", lambda: M5.Power.getExtCurrent(M5.Power.PORT.A))
R("pwr_charging", lambda: M5.Power.isCharging())
R("pwr_usb_out", lambda: M5.Power.getUsbOutput())
R("pwr_ext_out", lambda: M5.Power.getExtOutput())
# IMU / ALS / Touch
R("imu_accel", lambda: M5.Imu.getAccel())
R("imu_gyro", lambda: M5.Imu.getGyro())
R("als", lambda: M5.Als.getLightSensorData())
R("touch_count", lambda: M5.Touch.getCount())
# Buttons
R("btnA_released", lambda: BtnA.isReleased())
R("btnB_released", lambda: BtnB.isReleased())
# Speaker volume semantics
R("spk_setvolpct_09", lambda: M5.Speaker.begin() or M5.Speaker.setVolumePercentage(0.9))
R("spk_getvol_after_09", lambda: M5.Speaker.getVolume())
R("spk_getvolpct_after_09", lambda: M5.Speaker.getVolumePercentage())
R("spk_setvolpct_80", lambda: M5.Speaker.setVolumePercentage(80))
R("spk_getvol_after_80", lambda: M5.Speaker.getVolume())
R("spk_setvol_128", lambda: M5.Speaker.setVolume(128))
R("spk_getvolpct_after_128", lambda: M5.Speaker.getVolumePercentage())
R("spk_tone", lambda: M5.Speaker.tone(1000, 200))
R("spk_isPlaying", lambda: M5.Speaker.isPlaying())
# Mic
try:
    buf = bytearray(8000)
    M5.Mic.begin(); M5.Mic.record(buf, 8000, False)
    n = 0
    while M5.Mic.isRecording() and n < 100:
        time.sleep_ms(50); n += 1
    M5.Mic.end()
    nz = sum(1 for i in range(0, len(buf), 250) if buf[i] != 0)
    print("D1_MIC len=%d nonzero=%d" % (len(buf), nz))
except Exception as e:
    print("D1_MIC_FAIL", repr(e))
print("D1_RESULT")
for k,v in out: print("  ", k, "=", v)
print("D1_DONE")
