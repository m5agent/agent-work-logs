import M5
from M5 import *
import m5ui, lvgl as lv
print("B1B_START")
M5.begin()
m5ui.init()
page0 = m5ui.M5Page(bg_c=0x101010)
page0.screen_load()
out=[]
def R(k, fn):
    try:
        v = fn(); out.append((k, "OK" if v is None else "OK:"+str(v)))
    except Exception as e:
        out.append((k, "FAIL "+repr(e)))
fonts = ["font_montserrat_12","font_montserrat_14","font_montserrat_16","font_montserrat_18",
         "font_montserrat_24","font_montserrat_40","font_montserrat_44","font_montserrat_48",
         "AlibabaPuHuiTi_CN24","AlibabaSans_JP24","AlibabaSans_KR24"]
for fn in fonts:
    R("label_font_"+fn, lambda fn=fn: m5ui.M5Label("Ag8", x=5, y=5, text_c=0xFFFFFF, bg_c=0x000000,
        bg_opa=0, font=getattr(lv, fn), parent=page0))
sp = m5ui.M5Spinner(x=100, y=100, w=60, h=60, anim_t=1000, angle=0, bg_c=0x333333,
                    bg_c_indicator=0xFFFF00, parent=page0)
R("spinner_color_3arg", lambda: sp.set_spinner_color(0x2196F3, 255, lv.PART.MAIN | lv.STATE.DEFAULT))
R("spinner_color_2arg", lambda: sp.set_spinner_color(0x2196F3, 255))
btn = m5ui.M5Button(text="B", x=10, y=10, w=100, h=40, bg_c=0x2196F3, text_c=0xFFFFFF,
                    font=lv.font_montserrat_18, parent=page0)
R("btn_unset_shadow", lambda: btn.unset_shadow())
R("btn_set_pressed_effect", lambda: btn.set_pressed_effect(True))
mb = m5ui.M5Msgbox(title="M", x=10, y=10, w=200, h=120, parent=page0)
wn = m5ui.M5Win(x=10, y=10, w=200, h=120, parent=page0)
R("msgbox_unset_shadow", lambda: mb.unset_shadow())
R("win_unset_shadow", lambda: wn.unset_shadow())
R("msgbox_get_text", lambda: mb.get_text())
R("win_get_text", lambda: wn.get_text())
print("B1B_RESULT")
for k,v in out: print("  ", k, "=", v)
print("B1B_DONE")
