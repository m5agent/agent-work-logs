import M5
from M5 import *
import m5ui, lvgl as lv
print("B1_START")
M5.begin()
m5ui.init()
page0 = m5ui.M5Page(bg_c=0x101010)
page0.screen_load()
out = []
def R(k, fn):
    try:
        v = fn()
        out.append((k, "OK" if v is None else "OK:" + str(v)))
    except Exception as e:
        out.append((k, "FAIL " + repr(e)))

# --- M5Label parameter matrix ---
fonts = ["font_montserrat_12","font_montserrat_14","font_montserrat_16","font_montserrat_18",
         "font_montserrat_24","font_montserrat_40","font_montserrat_44","font_montserrat_48",
         "AlibabaPuHuiTi_CN24"]
for fn in fonts:
    R("label_font_" + fn, lambda fn=fn: m5ui.M5Label("Ag8", x=5, y=5, text_c=0xFFFFFF, bg_c=0x000000,
        bg_opa=0, font=getattr(lv, fn), parent=page0))
lbl = m5ui.M5Label("Base", x=5, y=5, text_c=0xFFFFFF, bg_c=0x123456, bg_opa=255,
                   font=lv.font_montserrat_24, parent=page0)
R("label_set_text", lambda: lbl.set_text("Changed"))
R("label_set_text_color", lambda: lbl.set_text_color(0xFF0000, 255, 0))
R("label_set_style_text_font", lambda: lbl.set_style_text_font(lv.font_montserrat_48, 0))
R("label_set_bg_color", lambda: lbl.set_bg_color(0x00FF00, 128, 0))
R("label_set_style_radius", lambda: lbl.set_style_radius(12, 0))
R("label_set_shadow", lambda: lbl.set_shadow(0xFF0000, 200, 3, 4, 4))
R("label_unset_shadow", lambda: lbl.unset_shadow())
R("label_set_pos", lambda: lbl.set_pos(30, 40))
R("label_set_x", lambda: lbl.set_x(31))
R("label_set_y", lambda: lbl.set_y(41))
R("label_set_size", lambda: lbl.set_size(200, 60))
R("label_set_width", lambda: lbl.set_width(150))
R("label_set_flag", lambda: lbl.set_flag(lv.obj.FLAG.HIDDEN, False))
R("label_toggle_flag", lambda: lbl.toggle_flag(lv.obj.FLAG.CLICKABLE))
R("label_set_state", lambda: lbl.set_state(lv.STATE.PRESSED, False))
R("label_toggle_state", lambda: lbl.toggle_state(lv.STATE.CHECKED))
for a in ("TOP_LEFT","TOP_MID","TOP_RIGHT","LEFT_MID","CENTER","RIGHT_MID","BOTTOM_LEFT","BOTTOM_MID","BOTTOM_RIGHT"):
    R("label_align_" + a, lambda a=a: lbl.align_to(page0, getattr(lv.ALIGN, a), 0, 0))

# --- M5Button ---
btn = m5ui.M5Button(text="Btn", x=20, y=200, w=120, h=50, bg_c=0x2196F3, text_c=0xFFFFFF,
                    font=lv.font_montserrat_18, parent=page0)
R("btn_get_btn_text", lambda: btn.get_btn_text())
R("btn_set_btn_text", lambda: btn.set_btn_text("New"))
R("btn_set_style_radius", lambda: btn.set_style_radius(15, 0))
R("btn_set_size", lambda: btn.set_size(140, 60))
R("btn_set_width", lambda: btn.set_width(160))
R("btn_set_height", lambda: btn.set_height(70))
R("btn_set_shadow", lambda: btn.set_shadow(0x000000, 200, 0, 3, 3))
R("btn_unset_shadow", lambda: btn.unset_shadow())
R("btn_set_pressed_effect", lambda: btn.set_pressed_effect(True))
R("btn_set_text_color", lambda: btn.set_text_color(0x000000, 255, 0))
R("btn_set_bg_color", lambda: btn.set_bg_color(0x00FF00, 255, 0))
R("btn_toggle_flag", lambda: btn.toggle_flag(lv.obj.FLAG.CLICKABLE))
R("btn_set_state", lambda: btn.set_state(lv.STATE.PRESSED, True))
R("btn_toggle_state", lambda: btn.toggle_state(lv.STATE.PRESSED))

# --- M5Arc ---
R("arc_modes", lambda: [m5ui.M5Arc(x=5,y=5,w=80,h=80,value=20,min_value=0,max_value=100,
   rotation=0, mode=getattr(lv.arc.MODE, m), bg_c=0x333333, bg_c_indicator=0x00FF00,
   bg_c_knob=0xFFFFFF, parent=page0) for m in ("NORMAL","SYMMETRICAL","REVERSE")] and "3modes")
arc = m5ui.M5Arc(x=100, y=100, w=120, h=120, value=10, min_value=0, max_value=200, rotation=45,
                 bg_c=0x333333, bg_c_indicator=0xFF0000, bg_c_knob=0xFFFFFF, parent=page0)
R("arc_get_value", lambda: arc.get_value())
R("arc_set_value", lambda: arc.set_value(123))
R("arc_set_range", lambda: arc.set_range(0, 300))
R("arc_set_rotation", lambda: arc.set_rotation(90))
R("arc_set_arc_color", lambda: arc.set_arc_color(0x00FF00, 0x0000FF, 0xFF00FF))
R("arc_set_mode", lambda: arc.set_mode(lv.arc.MODE.REVERSE))
R("arc_set_style_radius", lambda: arc.set_style_radius(8, 0))

# --- M5Bar ---
bar = m5ui.M5Bar(x=10, y=300, w=250, h=25, min_value=0, max_value=200, value=50,
                 is_show_value=True, bg_c=0x333333, color=0x00AAFF, parent=page0)
R("bar_get_value", lambda: bar.get_value())
R("bar_get_min", lambda: bar.get_min_value())
R("bar_get_max", lambda: bar.get_max_value())
R("bar_set_value", lambda: bar.set_value(150))
R("bar_set_range", lambda: bar.set_range(0, 100))
R("bar_set_bg_color", lambda: bar.set_bg_color(0x222222, 255, 0))
R("bar_set_bg_grad_color", lambda: bar.set_bg_grad_color(0x111111, 255, 0xFF0000, 255, lv.GRAD_DIR.VER, 0))
R("bar_set_style_radius", lambda: bar.set_style_radius(10, 0))
R("bar_set_size", lambda: bar.set_size(200, 30))

# --- M5Slider ---
sld = m5ui.M5Slider(x=10, y=340, w=250, h=20, mode=lv.slider.MODE.NORMAL, min_value=0,
                    max_value=100, value=25, bg_c=0x333333, color=0x00AAFF, parent=page0)
R("slider_get_value", lambda: sld.get_value())
R("slider_set_value", lambda: sld.set_value(75))
R("slider_set_range", lambda: sld.set_range(0, 200))
R("slider_get_min", lambda: sld.get_min_value())
R("slider_get_max", lambda: sld.get_max_value())
R("slider_set_mode", lambda: sld.set_mode(lv.slider.MODE.NORMAL))
R("slider_set_bg_grad_color", lambda: sld.set_bg_grad_color(0x000000, 255, 0x00FF00, 255, lv.GRAD_DIR.HOR, 0))

# --- M5Switch ---
sw = m5ui.M5Switch(x=10, y=380, w=90, h=45, bg_c=0x888888, bg_c_checked=0x00AA00,
                   circle_c=0xFFFFFF, parent=page0)
R("switch_add_state", lambda: sw.add_state(lv.STATE.CHECKED))
R("switch_has_state", lambda: sw.has_state(lv.STATE.CHECKED))
R("switch_remove_state", lambda: sw.remove_state(lv.STATE.CHECKED))
R("switch_set_direction", lambda: sw.set_direction(lv.DIR.RIGHT))
R("switch_set_size", lambda: sw.set_size(100, 50))
R("switch_set_style_radius", lambda: sw.set_style_radius(20, 0))

# --- M5Checkbox ---
cb = m5ui.M5Checkbox(title="Chk", value=True, x=120, y=380, title_c=0xFFFFFF,
                     title_font=lv.font_montserrat_18, bullet_border_c=0x2196F3,
                     bullet_bg_c=0xFFFFFF, parent=page0)
R("checkbox_get_text", lambda: cb.get_text())
R("checkbox_set_text", lambda: cb.set_text("Chk2"))
R("checkbox_set_border_color", lambda: cb.set_border_color(0xFF0000, 255, 0))
R("checkbox_set_bg_color", lambda: cb.set_bg_color(0x00FF00, 255, 0))
R("checkbox_set_style_text_font", lambda: cb.set_style_text_font(lv.font_montserrat_24, 0))

# --- M5LED ---
led = m5ui.M5LED(x=250, y=380, size=40, color=0x00FF00, on=True, parent=page0)
R("led_get_brightness", lambda: led.get_brightness())
R("led_set_brightness", lambda: led.set_brightness(60))
R("led_set_color", lambda: led.set_color(0xFF00FF))
R("led_off", lambda: led.off())
R("led_on", lambda: led.on())
R("led_toggle", lambda: led.toggle())
R("led_get_x", lambda: led.get_x())
R("led_get_y", lambda: led.get_y())
R("led_set_size", lambda: led.set_size(60, 60))

# --- M5Spinner ---
sp = m5ui.M5Spinner(x=330, y=380, w=60, h=60, anim_t=1200, angle=45, bg_c=0x333333,
                    bg_c_indicator=0xFFFF00, parent=page0)
R("spinner_set_spinner_color", lambda: sp.set_spinner_color(0x00FFFF, 0xFF00FF))
R("spinner_set_anim_params", lambda: sp.set_anim_params(1500, 90))
R("spinner_set_size", lambda: sp.set_size(70, 70))

print("B1_RESULT")
for k, v in out:
    print("  ", k, "=", v)
print("B1_DONE")
