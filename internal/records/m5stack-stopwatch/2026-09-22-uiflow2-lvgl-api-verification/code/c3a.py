import M5
from M5 import *
import m5ui, lvgl as lv
print("SPLIT_START")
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
# m5ui Canvas
for fmt in ("ARGB8888","RGB565","RGB565A8","RGB332","L8","A8"):
    R("canvas_fmt_"+fmt, lambda fmt=fmt: m5ui.M5Canvas(x=5, y=5, w=100, h=100,
        color_format=getattr(lv.COLOR_FORMAT, fmt), bg_c=0x000000, bg_opa=255, parent=page0) and "made")
cv = m5ui.M5Canvas(x=10, y=10, w=200, h=150, color_format=lv.COLOR_FORMAT.RGB565, bg_c=0x000000,
                   bg_opa=255, parent=page0)
R("canvas_begin_draw", lambda: cv.begin_draw())
R("canvas_fill_bg", lambda: cv.fill_bg(0x001122, 255))
R("canvas_set_px", lambda: cv.set_px(20, 20, 0xFF0000, 255))
R("canvas_get_px_color", lambda: hex(cv.get_px_color(20, 20)))
R("canvas_get_px_opa", lambda: cv.get_px_opa(20, 20))
R("canvas_draw_rect", lambda: cv.draw_rect(10, 10, 100, 50, radius=5, bg_c=0xFFD54F, bg_opa=255))
R("canvas_draw_arc", lambda: cv.draw_arc(120, 60, 30, 0x00FF00, 255, 3, 0, 180))
R("canvas_draw_triangle", lambda: cv.draw_triangle(140, 80, 170, 80, 155, 100, bg_c=0xFF8A65, bg_opa=255))
R("canvas_draw_line", lambda: cv.draw_line(10, 100, 150, 100, color=0xFF0000, opa=255, width=2))
R("canvas_draw_label", lambda: cv.draw_label("Hi", x=10, y=60, font=lv.font_montserrat_18, color=0xFFFFFF))
R("canvas_end_draw", lambda: cv.end_draw())
R("canvas_draw_png", lambda: cv.drawPng("/flash/res/img/uiflow.png", 5, 105))
R("canvas_draw_jpg", lambda: cv.drawJpg("/flash/res/img/default.jpg", 60, 105))
R("canvas_draw_bmp", lambda: cv.drawBmp("/flash/res/img/uiflow.bmp", 100, 105))
R("canvas_draw_qr", lambda: cv.drawQR("M5", 150, 105, 40, 1))
R("canvas_nested_newCanvas", lambda: cv.newCanvas(30, 30, 16, False))
R("canvas_set_style_radius", lambda: cv.set_style_radius(8, 0))
R("canvas_toggle_flag", lambda: cv.toggle_flag(lv.obj.FLAG.CLICKABLE))

# Image
R("image_default_jpg", lambda: m5ui.M5Image("/flash/res/img/default.jpg", x=250, y=10, parent=page0) and "made")
im = m5ui.M5Image("/flash/res/img/uiflow.png", x=250, y=60, parent=page0)
R("image_get_width", lambda: im.get_width())
R("image_get_height", lambda: im.get_height())
R("image_set_scale", lambda: im.set_scale(150))
R("image_set_rotation", lambda: im.set_rotation(45))
R("image_set_image", lambda: im.set_image("/flash/res/img/default.png"))
R("image_set_style_radius", lambda: im.set_style_radius(10, 0))

# TextArea
ta = m5ui.M5TextArea(text="abc", placeholder="ph", x=10, y=200, w=200, h=60,
                     font=lv.font_montserrat_18, bg_c=0x202020, border_c=0x00FF00,
                     text_c=0xFFFFFF, parent=page0)
R("ta_get_text", lambda: ta.get_text())
R("ta_set_text", lambda: ta.set_text("hello"))
R("ta_add_text", lambda: ta.add_text(" world"))
R("ta_set_placeholder_text", lambda: ta.set_placeholder_text("type here"))
R("ta_set_one_line", lambda: ta.set_one_line(True))
R("ta_set_max_length", lambda: ta.set_max_length(64))
R("ta_set_password_mode", lambda: ta.set_password_mode(True))
R("ta_set_accepted_chars", lambda: ta.set_accepted_chars("0123456789"))
R("ta_set_style_text_align", lambda: ta.set_style_text_align(lv.TEXT_ALIGN.CENTER, 0))
R("ta_set_style_text_font", lambda: ta.set_style_text_font(lv.font_montserrat_24, 0))

# Keyboard
for m in ("TEXT_LOWER","TEXT_UPPER","SPECIAL","NUMBER","USER_1","USER_2","USER_3","USER_4"):
    R("kb_mode_"+m, lambda m=m: m5ui.M5Keyboard(x=0, y=250, w=300, h=120,
        mode=getattr(lv.keyboard.MODE, m), target_textarea=ta, parent=page0) and "made")
kb = m5ui.M5Keyboard(x=0, y=250, w=300, h=120, mode=lv.keyboard.MODE.TEXT_LOWER,
                     target_textarea=ta, parent=page0)
R("kb_get_mode", lambda: kb.get_mode())
R("kb_set_mode", lambda: kb.set_mode(lv.keyboard.MODE.NUMBER))
R("kb_get_textarea", lambda: kb.get_textarea() is not None)
R("kb_set_textarea", lambda: kb.set_textarea(ta))
R("kb_set_popovers", lambda: kb.set_popovers(False))
R("kb_get_selected_button", lambda: kb.get_selected_button())
R("kb_get_button_text", lambda: kb.get_button_text(0))


print("SPLIT_RESULT")
for k,v in out: print("  ", k, "=", v)
print("SPLIT_DONE")
