import M5
import time
M5.begin()
M5.update()
print("MATRIX_READY")
deadline = time.ticks_add(time.ticks_ms(), 10000)
while time.ticks_diff(deadline, time.ticks_ms()) > 0:
    M5.update()
    if M5.BtnPWR.wasPressed() or M5.BtnPWR.wasClicked():
        print("MATRIX_PASS")
        break
    time.sleep_ms(5)
else:
    raise RuntimeError("No BtnPWR event")
