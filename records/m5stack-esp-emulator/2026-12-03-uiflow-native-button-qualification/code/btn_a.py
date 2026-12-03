import M5
import time
M5.begin()
M5.update()
button = M5.BtnA
print("MATRIX_READY")
deadline = time.ticks_add(time.ticks_ms(), 10000)
pressed = False
while time.ticks_diff(deadline, time.ticks_ms()) > 0:
    M5.update()
    if button.isPressed():
        pressed = True
    elif pressed:
        print("MATRIX_PASS")
        break
    time.sleep_ms(5)
else:
    raise RuntimeError("No complete BtnA edge")
