import M5
from M5 import *
import m5ui, lvgl as lv
print("B2_START")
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

# ---- Chart ----
for t in ("LINE","BAR","SCATTER"):
    R("chart_type_"+t, lambda t=t: m5ui.M5Chart(x=5, y=5, w=200, h=100,
        chart_type=getattr(lv.chart.TYPE, t), point_num=10, parent=page0) and "made")
ch = m5ui.M5Chart(x=5, y=120, w=400, h=150, chart_type=lv.chart.TYPE.LINE, point_num=10, parent=page0)
R("chart_x_axis_init", lambda: ch.x_axis_init(width=380, height=40, mode=lv.scale.MODE.HORIZONTAL_BOTTOM,
    min_value=0, max_value=200, major_ticks=5, major_tick_len=10, minor_ticks=2, minor_tick_len=5, label_show=True))
R("chart_y_axis1_init", lambda: ch.y_axis1_init(width=40, height=140, mode=lv.scale.MODE.VERTICAL_LEFT,
    min_value=0, max_value=100, major_ticks=5, major_tick_len=10, minor_ticks=2, minor_tick_len=5, label_show=True))
R("chart_y_axis2_init", lambda: ch.y_axis2_init(width=40, height=140, mode=lv.scale.MODE.VERTICAL_RIGHT,
    min_value=0, max_value=10, major_ticks=5, major_tick_len=10, minor_ticks=2, minor_tick_len=5, label_show=True))
R("chart_set_axis_range", lambda: ch.set_axis_range(lv.chart.AXIS.PRIMARY_Y, 0, 300))
R("chart_add_series", lambda: ch.add_series(0xFF0000, lv.chart.AXIS.PRIMARY_Y) and "s")
s = ch.add_series(0x00FF00, lv.chart.AXIS.PRIMARY_Y)
R("chart_get_series_color", lambda: hex(ch.get_series_color(s)))
R("chart_set_series_color", lambda: ch.set_series_color(s, 0x0000FF))
R("chart_set_series_values", lambda: ch.set_series_values(s, [10,20,30,40,50]))
R("chart_set_next_value", lambda: ch.set_next_value(s, 60))
R("chart_get_type", lambda: ch.get_type())
R("chart_get_point_count", lambda: ch.get_point_count())
R("chart_set_point_count", lambda: ch.set_point_count(20))
R("chart_set_type", lambda: ch.set_type(lv.chart.TYPE.BAR))
R("chart_set_update_mode", lambda: ch.set_update_mode(lv.chart.UPDATE_MODE.SHIFT))
R("chart_set_div_line_count", lambda: ch.set_div_line_count(4, 4))
R("chart_get_pressed_point", lambda: ch.get_pressed_point())
R("chart_hide_series", lambda: ch.hide_series(s))
R("chart_remove_series", lambda: ch.remove_series(s))
R("chart_set_style_size", lambda: ch.set_style_size(3, 3, 0))
R("chart_set_border_color", lambda: ch.set_border_color(0xFF00FF, 255, 0))
R("chart_set_style_border_width", lambda: ch.set_style_border_width(2, 0))

# ---- Table ----
tb = m5ui.M5Table(x=5, y=280, w=300, h=150, row_cnt=3, col_cnt=3, parent=page0)
R("table_set_cell", lambda: tb.set_cell_value(0, 0, "A"))
R("table_get_cell", lambda: tb.get_cell_value(0, 0))
R("table_row_count", lambda: tb.get_row_count())
R("table_col_count", lambda: tb.get_column_count())
R("table_set_row_count", lambda: tb.set_row_count(4))
R("table_set_col_count", lambda: tb.set_column_count(4))
R("table_set_column_width", lambda: tb.set_column_width(0, 60))
R("table_get_column_width", lambda: tb.get_column_width(0))
R("table_get_x", lambda: tb.get_x())
R("table_get_y", lambda: tb.get_y())
R("table_set_size", lambda: tb.set_size(350, 160))

# ---- Scale (all show modes) ----
for m in ("HORIZONTAL_TOP","HORIZONTAL_BOTTOM","VERTICAL_LEFT","VERTICAL_RIGHT","ROUND_INNER","ROUND_OUTER"):
    R("scale_mode_"+m, lambda m=m: m5ui.M5Scale(x=5, y=5, w=120, h=120, start_pos=0, end_pos=100,
        tick_count=11, tick_every=2, show_mode=getattr(lv.scale.MODE, m), parent=page0) and "made")
sc = m5ui.M5Scale(x=5, y=5, w=200, h=40, start_pos=0, end_pos=100, tick_count=11, tick_every=2,
                  show_mode=lv.scale.MODE.HORIZONTAL_BOTTOM, parent=page0)
R("scale_set_range", lambda: sc.set_range(0, 200))
R("scale_set_total_tick_count", lambda: sc.set_total_tick_count(21))
R("scale_set_major_tick_every", lambda: sc.set_major_tick_every(4))
R("scale_set_label_show", lambda: sc.set_label_show(True))
R("scale_set_mode", lambda: sc.set_mode(lv.scale.MODE.HORIZONTAL_TOP))
R("scale_set_text_src", lambda: sc.set_text_src("%d"))
R("scale_set_line_color", lambda: sc.set_line_color(0x00FF00, 255, 0))
R("scale_set_style_line_width", lambda: sc.set_style_line_width(3, 0))
R("scale_set_text_color", lambda: sc.set_text_color(0xFFFFFF, 255, 0))
R("scale_set_style_text_font", lambda: sc.set_style_text_font(lv.font_montserrat_18, 0))

# ---- Spinbox ----
sb = m5ui.M5Spinbox(x=5, y=5, w=150, h=60, value=50, min_value=0, max_value=100, digit_count=3,
                    prec=0, font=lv.font_montserrat_24, parent=page0)
R("spin_get_value", lambda: sb.get_value())
R("spin_set_value", lambda: sb.set_value(88))
R("spin_set_range", lambda: sb.set_range(0, 999))
R("spin_set_digit_format", lambda: sb.set_digit_format(4, 1))
R("spin_set_step", lambda: sb.set_step(5))
R("spin_value2raw", lambda: sb.value2raw(10))
R("spin_raw2value", lambda: sb.raw2value(10))

# ---- Roller ----
for m in ("NORMAL","INFINITE"):
    R("roller_mode_"+m, lambda m=m: m5ui.M5Roller(x=5, y=5, w=100, h=120, options=["A","B","C"],
        mode=getattr(lv.roller.MODE, m), selected=1, visible_row_count=2,
        font=lv.font_montserrat_18, parent=page0) and "made")
rl = m5ui.M5Roller(x=5, y=5, w=100, h=120, options=["A","B"], mode=lv.roller.MODE.NORMAL,
                   selected=0, visible_row_count=2, font=lv.font_montserrat_18, parent=page0)
R("roller_get_options", lambda: rl.get_options())
R("roller_get_option_count", lambda: rl.get_option_count())
R("roller_get_selected", lambda: rl.get_selected())
R("roller_get_selected_str", lambda: rl.get_selected_str())
R("roller_set_options", lambda: rl.set_options(["X","Y","Z"]))
R("roller_set_visible_row_count", lambda: rl.set_visible_row_count(3))
R("roller_set_bg_color", lambda: rl.set_bg_color(0x222222, 255, 0))
R("roller_set_border_color", lambda: rl.set_border_color(0xFF0000, 255, 0))
R("roller_set_style_border_width", lambda: rl.set_style_border_width(2, 0))

# ---- Dropdown ----
for d in ("LEFT","RIGHT","TOP","BOTTOM"):
    R("dd_dir_"+d, lambda d=d: m5ui.M5Dropdown(x=20, y=200, w=120, h=lv.SIZE_CONTENT,
        options=["p","q","r"], direction=getattr(lv.DIR, d), show_selected=True,
        font=lv.font_montserrat_18, parent=page0) and "made")
dd = m5ui.M5Dropdown(x=20, y=200, w=120, options=["o1","o2"], direction=lv.DIR.BOTTOM,
                     show_selected=False, font=lv.font_montserrat_18, parent=page0)
R("dd_get_options", lambda: dd.get_options())
R("dd_get_option_count", lambda: dd.get_option_count())
R("dd_get_selected", lambda: dd.get_selected())
R("dd_get_selected_str", lambda: dd.get_selected_str())
R("dd_add_option", lambda: dd.add_option("o3", 1))
R("dd_get_option_index", lambda: dd.get_option_index("o3"))
R("dd_set_selected_highlight", lambda: dd.set_selected_highlight(True))
R("dd_get_text", lambda: dd.get_text())
R("dd_set_text", lambda: dd.set_text("o2"))
R("dd_clear_options", lambda: dd.clear_options())
R("dd_set_options", lambda: dd.set_options(["a","b"]))
R("dd_set_dir", lambda: dd.set_dir(lv.DIR.TOP))

# ---- Calendar ----
for st in ("arrow","dropdown",None):
    R("cal_style_"+str(st), lambda st=st: m5ui.M5Calendar(x=5, y=5, w=200, h=150, style=st,
        today_date=[2026,9,22], show_month=[2026,9], parent=page0) and "made")
cal = m5ui.M5Calendar(x=5, y=5, w=200, h=150, style="arrow", today_date=[2026,9,22],
                      show_month=[2026,9], parent=page0)
R("cal_set_month_shown", lambda: cal.set_month_shown(2026, 12))
R("cal_set_highlighted_dates", lambda: cal.set_highlighted_dates([1,2,3]))
R("cal_set_calendar_style", lambda: cal.set_calendar_style("dropdown"))
R("cal_set_style_radius", lambda: cal.set_style_radius(8, 0))

# ---- Line ----
ln = m5ui.M5Line(points=[0,0,50,50,100,0], width=3, color=0x2196F3, rounded=True, parent=page0)
R("line_add_point", lambda: ln.add_point(150, 40))
R("line_set_points", lambda: ln.set_points([0,0,20,20,40,0]))
R("line_set_line_color", lambda: ln.set_line_color(0xFFAA00, 255, 0))
R("line_set_style_line_width", lambda: ln.set_style_line_width(4, 0))
R("line_set_style_radius", lambda: ln.set_style_radius(5, 0))

print("B2_RESULT")
for k,v in out: print("  ", k, "=", v)
print("B2_DONE")
