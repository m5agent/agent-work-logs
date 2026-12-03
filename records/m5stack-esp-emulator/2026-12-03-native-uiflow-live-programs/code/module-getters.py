import json

import M5

def report(label, operation):
    print("UIFLOW_API_START", label)
    try:
        value = operation()
        print("UIFLOW_API", json.dumps([label, "returned", value]))
    except Exception as exc:
        print("UIFLOW_API", json.dumps([label, type(exc).__name__, str(exc)]))

def imported(name):
    return type(__import__(name)).__name__

def m5_get(name, method):
    return getattr(getattr(M5, name), method)()

report("M5.begin", M5.begin)
report("M5.getBoard", M5.getBoard)
report("M5.exports", lambda: dir(M5))
report("machine.exports", lambda: dir(__import__("machine")))
help("modules")
for name, methods in (
    ("Lcd", ("width", "height", "getRotation", "isEPD")),
    ("Speaker", ("isEnabled", "isRunning", "getVolume")),
    ("Mic", ("isEnabled", "isRunning")),
    ("Imu", ("isEnabled", "getAccel", "getGyro", "getMag")),
    ("Rtc", ("isEnabled", "getDateTime")),
    ("Power", ("getBatteryLevel", "getBatteryVoltage", "isCharging")),
    ("Touch", ("getCount",)),
    ("BtnA", ("isPressed",)),
    ("BtnB", ("isPressed",)),
    ("BtnC", ("isPressed",)),
    ("BtnPWR", ("isPressed",)),
):
    report("M5." + name, lambda: type(getattr(M5, name)).__name__)
    for method in methods:
        report("M5." + name + "." + method, lambda: m5_get(name, method))

for name in ("machine", "esp32", "network", "bluetooth", "m5ui", "lvgl",
             "widgets", "sdcard", "camera", "audio", "unit", "module", "hat", "base"):
    report("import " + name, lambda: imported(name))

report("M5.Widgets", lambda: type(M5.Widgets).__name__)
report("M5.Widgets.FONTS", lambda: type(M5.Widgets.FONTS).__name__)
report("machine.freq", lambda: __import__("machine").freq())
report("machine.RTC.datetime", lambda: __import__("machine").RTC().datetime())
report("network.WLAN.active", lambda: __import__("network").WLAN(__import__("network").STA_IF).active())
report("bluetooth.BLE.active", lambda: __import__("bluetooth").BLE().active())
report("m5ui.init", lambda: __import__("m5ui").init())
print("UIFLOW_GETTERS_DONE")
