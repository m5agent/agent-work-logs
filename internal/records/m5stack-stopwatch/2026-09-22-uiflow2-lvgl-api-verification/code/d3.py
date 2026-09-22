import M5
from M5 import *
import m5ui, lvgl as lv, os
print("D3_START")
M5.begin()
m5ui.init()
page0 = m5ui.M5Page(bg_c=0x101010)
page0.screen_load()
print("D3_HAS_M5Led", hasattr(m5ui, "M5Led"), "M5LED", hasattr(m5ui, "M5LED"))
try:
    s = m5ui.M5Scale(x=5, y=5, w=100, h=20, start_pos=0, end_pos=100, tick_count=11,
                     tick_every=2, mode=lv.scale.MODE.HORIZONTAL_TOP, parent=page0)
    print("D3_SCALE_mode_OK")
except Exception as e:
    print("D3_SCALE_mode_FAIL", repr(e))
try:
    s = m5ui.M5Scale(x=5, y=5, w=100, h=20, start_pos=0, end_pos=100, tick_count=11,
                     tick_every=2, show_mode=lv.scale.MODE.HORIZONTAL_TOP, parent=page0)
    print("D3_SCALE_show_mode_OK")
except Exception as e:
    print("D3_SCALE_show_mode_FAIL", repr(e))
# missing methods re-check
mb = m5ui.M5Msgbox(title="M", x=10, y=10, w=200, h=120, parent=page0)
wn = m5ui.M5Win(x=10, y=10, w=200, h=120, parent=page0)
for nm, obj in (("msgbox", mb), ("win", wn), ("roller", m5ui.M5Roller(x=5,y=5,w=80,h=80,options=["a"],parent=page0))):
    miss = [m for m in ("get_text","set_text","set_long_mode","set_shadow","unset_shadow","event")
            if not hasattr(obj, m)]
    print("D3_MISSING", nm, miss)
print("D3_AUDIO_DIR", os.listdir("/flash/res/audio"))
print("D3_IMG_DIR", os.listdir("/flash/res/img"))
try:
    M5.Speaker.begin()
    M5.Speaker.playWavFile("/flash/res/audio/poweron_2_5s.wav")
    print("D3_WAV_OK")
except Exception as e:
    print("D3_WAV_FAIL", repr(e))
try:
    im = m5ui.M5Image("/flash/res/img/defalut.jpg", x=10, y=10, parent=page0)
    print("D3_DEFALUT_IMG", im.get_width(), im.get_height())
except Exception as e:
    print("D3_DEFALUT_IMG_FAIL", repr(e))
print("D3_DONE")
