import M5
from M5 import *
import m5ui, lvgl as lv
print("C3_START")
M5.begin()
m5ui.init()
out=[]
def R(k, fn):
    try:
        v = fn(); out.append((k, "OK" if v is None else "OK:"+str(v)))
    except Exception as e:
        out.append((k, "FAIL "+repr(e)))
scr = lv.screen_active()

# ---- lv label ----
lbl = lv.label(scr)
R("label_set_text", lambda: lbl.set_text("Hello LVGL"))
R("label_get_text", lambda: lbl.get_text())
R("label_set_pos", lambda: lbl.set_pos(10, 10))
R("label_set_style_text_color", lambda: lbl.set_style_text_color(lv.color_hex(0x00FF00), 0))
R("label_set_style_text_font", lambda: lbl.set_style_text_font(lv.font_montserrat_40, 0))
R("label_set_style_text_align", lambda: lbl.set_style_text_align(lv.TEXT_ALIGN.CENTER, 0))
R("label_set_style_text_decor", lambda: lbl.set_style_text_decor(lv.TEXT_DECOR.UNDERLINE, 0))
R("label_set_style_text_letter_space", lambda: lbl.set_style_text_letter_space(2, 0))
R("label_set_style_text_line_space", lambda: lbl.set_style_text_line_space(4, 0))
R("label_set_long_mode_wrap", lambda: lbl.set_long_mode(lv.LABEL.LONG.WRAP))
R("label_set_long_mode_dot", lambda: lbl.set_long_mode(lv.LABEL.LONG.DOT))
R("label_set_long_mode_scroll_circ", lambda: lbl.set_long_mode(lv.LABEL.LONG.SCROLL_CIRCULAR))
R("label_set_long_mode_clip", lambda: lbl.set_long_mode(lv.LABEL.LONG.CLIP))
R("label_set_recolor", lambda: lbl.set_recolor(True))
R("label_text_get_size", lambda: lv.text_get_size(lbl))
R("label_text_get_width", lambda: lv.text_get_width(lbl))
R("label_long_modes", lambda: [m for m in dir(lv.LABEL.LONG) if not m.startswith("_")])

# ---- arc ----
arc = lv.arc(scr)
R("arc_set_size", lambda: arc.set_size(150, 150))
R("arc_set_value", lambda: arc.set_value(40))
R("arc_get_value", lambda: arc.get_value())
R("arc_set_range", lambda: arc.set_range(0, 200))
R("arc_set_rotation", lambda: arc.set_rotation(135))
R("arc_set_bg_angles", lambda: arc.set_bg_angles(0, 360))
R("arc_set_angles", lambda: arc.set_angles(0, 180))
R("arc_set_style_arc_width", lambda: arc.set_style_arc_width(8, 0))
R("arc_set_style_arc_rounded", lambda: arc.set_style_arc_rounded(True, 0))

# ---- bar ----
bar = lv.bar(scr)
R("bar_set_size", lambda: bar.set_size(200, 20))
R("bar_set_value", lambda: bar.set_value(60, lv.ANIM.OFF))
R("bar_get_value", lambda: bar.get_value())
R("bar_set_range", lambda: bar.set_range(0, 200))
R("bar_set_mode", lambda: bar.set_mode(lv.bar.MODE.SYMMETRICAL))
R("bar_set_start_value", lambda: bar.set_start_value(50, lv.ANIM.OFF))

# ---- chart ----
chart = lv.chart(scr)
R("chart_set_type", lambda: chart.set_type(lv.chart.TYPE.BAR))
R("chart_set_point_count", lambda: chart.set_point_count(12))
s = chart.add_series(lv.color_hex(0xFF0000), lv.chart.AXIS.PRIMARY_Y)
R("chart_add_series", lambda: s is not None)
R("chart_set_series_values", lambda: chart.set_series_values(s, [1,2,3,4,5,6,7,8,9,10,11,12]))

# ---- table ----
tl = lv.table(scr)
R("table_set_size", lambda: tl.set_size(200, 100))
R("table_set_cell_value", lambda: tl.set_cell_value(0, 0, "A1"))
R("table_get_cell_value", lambda: tl.get_cell_value(0, 0))

# ---- canvas ----
try:
    buf = bytearray(100 * 50 * 2)
    cvs = lv.canvas(scr)
    R("canvas_set_buffer", lambda: cvs.set_buffer(buf, 100, 50, lv.COLOR_FORMAT.RGB565))
    R("canvas_set_px", lambda: cvs.set_px(5, 5, lv.color_hex(0xFF0000), 255))
    R("canvas_fill_bg", lambda: cvs.fill_bg(lv.color_hex(0x0000FF), 255))
    R("canvas_get_px", lambda: cvs.get_px(5, 5))
except Exception as e:
    out.append(("canvas_constructor", "FAIL " + repr(e)))

# ---- image + fs ----
R("fs_get_letters", lambda: lv.fs_get_letters())
R("fs_is_ready", lambda: lv.fs_is_ready("A") if hasattr(lv, "fs_is_ready") else "n/a")
img = lv.image(scr)
for src in ("A:/flash/res/img/uiflow.png", "S:/flash/res/img/uiflow.png",
            "/flash/res/img/uiflow.png", "A:/flash/res/img/default.jpg",
            "A:/flash/res/img/uiflow.bmp"):
    try:
        img.set_src(src)
        print("C3_IMG_OK", src, img.get_width(), img.get_height())
    except Exception as e:
        print("C3_IMG_FAIL", src, repr(e))
R("image_set_rotation", lambda: img.set_rotation(900))
R("image_set_scale", lambda: img.set_scale(200))
R("image_set_inner_align", lambda: img.set_inner_align(lv.IMAGE_ALIGN.CENTER))
R("image_objects", lambda: [n for n in dir(lv) if n.startswith("image_")][:20])

# ---- decoders ----
for fn in ("bmp_init", "lodepng_init", "gif_init"):
    R("decoder_" + fn, lambda fn=fn: getattr(lv, fn)() if hasattr(lv, fn) else "missing")
print("C3_RESULT")
for k,v in out: print("  ", k, "=", v)
print("C3_DONE")
