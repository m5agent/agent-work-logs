import M5
from M5 import *
import m5ui, lvgl as lv
print("C4_START")
M5.begin()
m5ui.init()
out=[]
def R(k, fn):
    try:
        v = fn(); out.append((k, "OK" if v is None else "OK:"+str(v)))
    except Exception as e:
        out.append((k, "FAIL "+repr(e)))
scr = lv.screen_active()
print("C4_LONG_MODE", [n for n in dir(lv.label.LONG_MODE) if not n.startswith("_")])
lbl = lv.label(scr)
lbl.set_text("Long Mode Text")
lbl.set_style_text_font(lv.font_montserrat_24, 0)
lbl.set_size(120, 60)
for m in ("WRAP","DOT","SCROLL","SCROLL_CIRCULAR","CLIP"):
    R("label_long_" + m, lambda m=m: lbl.set_long_mode(getattr(lv.label.LONG_MODE, m)))
R("label_get_long_mode", lambda: lbl.get_long_mode())
R("label_set_recolor", lambda: lbl.set_recolor(True))
R("label_get_recolor", lambda: lbl.get_recolor())
R("label_text_get_size", lambda: lv.text_get_size(lbl, lv.font_montserrat_24, 0, 0, 400))
for src in ["/flash/res/img/uiflow.png", "/flash/res/img/default.jpg",
            "/flash/res/img/uiflow.bmp", "/flash/res/img/uiflow.jpg",
            "/flash/res/img/default.png", "/flash/res/img/m5stack.pbm",
            "A:/flash/res/img/uiflow.png"]:
    try:
        im = lv.image(scr)
        im.set_src(src)
        lv.timer_handler()
        print("C4_IMG", src, "->", im.get_width(), "x", im.get_height())
    except Exception as e:
        print("C4_IMG_FAIL", src, repr(e))
for cls, en in (("image","ALIGN"), ("bar","MODE"), ("arc","MODE"), ("chart","TYPE"),
                ("dropdown","DIR"), ("roller","MODE"), ("slider","MODE"), ("table","CELL_CTRL")):
    try:
        print("C4_ENUM", cls, en, [n for n in dir(getattr(getattr(lv, cls), en)) if not n.startswith("_")][:9])
    except Exception as e:
        print("C4_ENUM_FAIL", cls, en, repr(e))
print("C4_RESULT")
for k,v in out: print("  ", k, "=", v)
print("C4_DONE")
