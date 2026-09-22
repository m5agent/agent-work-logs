import M5
from M5 import *
import m5ui, lvgl as lv
print("A3_START")
M5.begin()
m5ui.init()
D = M5.Display
D.setRotation(0)
D.fillScreen(0x000000)
c = D.newCanvas(120, 60, 16, True)
print("A3_CANVAS_METHODS", sorted([n for n in dir(c) if not n.startswith("_")]))
for bpp in (2, 8, 16, 24):
    try:
        cc = D.newCanvas(80, 40, bpp, False)
        cc.fillScreen(0x224466)
        cc.drawCircle(20, 20, 12, 0xFF0000)
        cc.drawString("C", 5, 5)
        cc.push(40, 60 + bpp)
        print("A3_CANVAS_OK", bpp, cc.getColorDepth())
    except Exception as e:
        print("A3_CANVAS_FAIL", bpp, repr(e))
try:
    c.push(200, 60); print("A3_PUSH_OK")
except Exception as e:
    print("A3_PUSH_FAIL", repr(e))
print("A3_LV_TEXT_FUNCS", sorted([n for n in dir(lv) if n.startswith("text_")]))
print("A3_LV_CANVAS_FUNCS", sorted([n for n in dir(lv) if n.startswith("canvas_")]))
scr = lv.screen_active()
fonts = ["font_montserrat_12","font_montserrat_14","font_montserrat_16","font_montserrat_18",
         "font_montserrat_24","font_montserrat_40","font_montserrat_44","font_montserrat_48",
         "AlibabaPuHuiTi_CN24","AlibabaSans_JP24","AlibabaSans_KR24"]
lbl = lv.label(scr)
lbl.set_pos(10, 10)
lbl.set_text("Ag8")
for n in fonts:
    try:
        lbl.set_style_text_font(getattr(lv, n), 0)
        print("A3_LVFONT_OK", n, lbl.get_self_width(), lbl.get_self_height())
    except Exception as e:
        print("A3_LVFONT_FAIL", n, repr(e))
print("A3_DONE")
