import time
from hardware import MatrixKeyboard

kb = MatrixKeyboard()
print("PROBE_BASELINE_P2_START")
got = []

def cb(k):
    key = kb.get_key()
    got.append(key)
    print("CB_START", len(got), key)
    time.sleep_ms(1500)
    print("CB_END", len(got), key)

kb.set_callback(cb)
print("PROBE_READY")
t0 = time.ticks_ms()
while time.ticks_diff(time.ticks_ms(), t0) < 9000:
    time.sleep_ms(20)
print("PHASE2_SLOW", len(got), got)
t1 = time.ticks_ms()
while time.ticks_diff(time.ticks_ms(), t1) < 5000:
    time.sleep_ms(20)
print("PROBE_DONE", len(got), got)
kb.set_callback(None)
kb.deinit()
print("PROBE_CLEAN")
