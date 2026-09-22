import M5
from M5 import *
import m5ui, lvgl as lv
print("B2B_START")
M5.begin()
m5ui.init()
page0 = m5ui.M5Page(bg_c=0x101010)
page0.screen_load()
print("MODES", lv.scale.MODE.HORIZONTAL_TOP, lv.scale.MODE.HORIZONTAL_BOTTOM,
      lv.scale.MODE.VERTICAL_LEFT, lv.scale.MODE.VERTICAL_RIGHT,
      lv.scale.MODE.ROUND_INNER, lv.scale.MODE.ROUND_OUTER)
for name in ("HORIZONTAL_TOP","HORIZONTAL_BOTTOM","VERTICAL_LEFT","VERTICAL_RIGHT","ROUND_INNER","ROUND_OUTER"):
    try:
        s = m5ui.M5Scale(x=5, y=5, w=100, h=100, start_pos=0, end_pos=100, tick_count=11,
                         tick_every=2, show_mode=getattr(lv.scale.MODE, name), parent=page0)
        print("SCALE_OK", name)
    except Exception as e:
        print("SCALE_FAIL", name, repr(e))
sb = m5ui.M5Spinbox(x=5, y=5, w=100, h=50, value=50, min_value=0, max_value=100, digit_count=3,
                    prec=1, font=lv.font_montserrat_18, parent=page0)
for args in ((10,), (10,3), (10,3,1)):
    try:
        print("V2R", args, sb.value2raw(*args))
    except Exception as e:
        print("V2R_FAIL", args, repr(e))
for args in ((100,), (100,3), (100,3,1)):
    try:
        print("R2V", args, sb.raw2value(*args))
    except Exception as e:
        print("R2V_FAIL", args, repr(e))
ch = m5ui.M5Chart(x=5, y=5, w=200, h=100, chart_type=lv.chart.TYPE.LINE, point_num=10, parent=page0)
s = ch.add_series(0xFF0000, lv.chart.AXIS.PRIMARY_Y)
for args in ((s,), (s, True), (s, False)):
    try:
        print("HIDE", args, ch.hide_series(*args))
    except Exception as e:
        print("HIDE_FAIL", args, repr(e))
print("B2B_DONE")
