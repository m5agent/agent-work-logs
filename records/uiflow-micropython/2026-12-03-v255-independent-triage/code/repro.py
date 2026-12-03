import M5
M5.begin()
print("REVIEW_BOARD", M5.getBoard())
from hardware import RGB
print("REVIEW_RGB", RGB() is None)
print("REVIEW_POWER", M5.Power.getBatteryLevel())
for func, args in ((M5.Led.setAllColor,(1,2,3)), (M5.Led.setColor,(0,1,2,3)), (M5.Led.setAllColor,(0x010203,))):
    try:
        func(*args)
        print("REVIEW_LED_OK", len(args))
    except Exception as e:
        print("REVIEW_LED_ERROR", len(args), repr(e))
rec = M5.Mic.isRecording()
print("REVIEW_MIC", rec, type(rec))
print("PROBE_DONE")
