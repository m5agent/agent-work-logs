import M5
from M5 import *
import m5ui, lvgl as lv
print("C5_START")
M5.begin()
m5ui.init()
scr = lv.screen_active()
try:
    buf = bytearray(16)
    print("C5_LETTERS", lv.fs_get_letters(buf), buf)
except Exception as e:
    print("C5_LETTERS_FAIL", repr(e))
for i in range(4):
    try:
        print("C5_READY", i, lv.fs_is_ready(i))
    except Exception as e:
        print("C5_READY_FAIL", i, repr(e))
try:
    print("C5_FS_INIT", lv.fs_init())
except Exception as e:
    print("C5_FS_INIT_FAIL", repr(e))
for src in ("A:/flash/res/img/uiflow.png", "/flash/res/img/uiflow.png", "S:/flash/res/img/uiflow.png"):
    try:
        im = lv.image(scr)
        im.set_src(src)
        lv.timer_handler()
        print("C5_IMG", src, im.get_width(), im.get_height())
    except Exception as e:
        print("C5_IMG_FAIL", src, repr(e))
# m5ui image for comparison
try:
    mi = m5ui.M5Image("/flash/res/img/uiflow.png", x=10, y=10, parent=m5ui.M5Page(bg_c=0x000000))
    print("C5_M5UI_IMG", mi.get_width(), mi.get_height())
except Exception as e:
    print("C5_M5UI_IMG_FAIL", repr(e))
print("C5_DONE")
