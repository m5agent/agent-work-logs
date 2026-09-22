import M5
from M5 import *
import m5ui, lvgl as lv
print("VIS_START")
M5.begin()
m5ui.init()
page0 = m5ui.M5Page(bg_c=0xFFFFFF)
m5ui.M5Label("UIFLOW2", x=140, y=30, text_c=0x000000, bg_c=0xFFFFFF, bg_opa=0,
             font=lv.font_montserrat_48, parent=page0)
m5ui.M5Bar(x=100, y=120, w=270, h=30, min_value=0, max_value=100, value=70,
           is_show_value=True, bg_c=0xDDDDDD, color=0x0077FF, parent=page0)
m5ui.M5Arc(x=155, y=170, w=160, h=160, value=65, min_value=0, max_value=100,
           bg_c=0xDDDDDD, bg_c_indicator=0x00AA44, bg_c_knob=0x333333, parent=page0)
ch = m5ui.M5Chart(x=70, y=340, w=330, h=110, chart_type=lv.chart.TYPE.LINE, point_num=6, parent=page0)
ch.x_axis_init(); ch.y_axis1_init()
s = ch.add_series(0xFF6600, lv.chart.AXIS.PRIMARY_Y)
ch.set_series_values(s, [10, 40, 25, 70, 55, 90])
page0.screen_load()
print("VIS_RENDERED")
