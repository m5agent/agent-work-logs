import time
from hardware import MatrixKeyboard

kb = MatrixKeyboard()
got = []

def cb(k):
    key = kb.get_key()
    got.append(key)
    print("CBX", len(got), key)
    if key == ord("b"):
        raise ValueError("callback boom")

kb.set_callback(cb)
print("EXC_READY")
t0 = time.ticks_ms()
while time.ticks_diff(time.ticks_ms(), t0) < 4000:
    time.sleep_ms(20)
print("EXC_DONE", len(got), got)
kb.set_callback(None)
kb.deinit()
print("EXC_CLEAN")
