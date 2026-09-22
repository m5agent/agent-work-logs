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
# ButtonMatrix
ctrl = [n for n in dir(lv.buttonmatrix.CTRL) if not n.startswith("_")]
print("B3_BM_CTRL", ctrl)
bm = m5ui.M5ButtonMatrix(map=["1","2","3","\n","4","5","6"], x=0, y=380, w=200, h=100,
                         target_textarea=ta, parent=page0)
R("bm_get_button_text", lambda: bm.get_button_text(0))
R("bm_set_button_width", lambda: bm.set_button_width(0, 60))
for c in ctrl:
    R("bm_ctrl_"+c, lambda c=c: bm.set_button_ctrl(0, getattr(lv.buttonmatrix.CTRL, c)))
R("bm_set_button_ctrl_all", lambda: bm.set_button_ctrl_all(lv.buttonmatrix.CTRL.CHECKABLE))
R("bm_clear_button_ctrl_all", lambda: bm.clear_button_ctrl_all(lv.buttonmatrix.CTRL.CHECKABLE))
R("bm_move_to_index", lambda: bm.move_to_index(0))
R("bm_get_selected_button", lambda: bm.get_selected_button())
R("bm_get_textarea", lambda: bm.get_textarea() is not None)
R("bm_set_textarea", lambda: bm.set_textarea(ta))
try:
    import inspect
    print("B3_BM_VALUE_CHANGED", bm.value_changed_event)
except Exception as e:
    print("B3_BM_VALUE_CHANGED_FAIL", repr(e))
try:
    print("B3_BM_TOGGLE", bm.toggle_button_ctrl(0, lv.buttonmatrix.CTRL.CHECKABLE))
except Exception as e:
    print("B3_BM_TOGGLE_FAIL", repr(e))

# List
ls = m5ui.M5List(x=220, y=380, w=200, h=120, parent=page0)
R("list_add_text", lambda: ls.add_text("Item"))
R("list_add_button", lambda: ls.add_button(lv.SYMBOL.BULLET, "Home", h=30, bg_c=0x333333,
    text_c=0xFFFFFF, font=lv.font_montserrat_18) and "btn")
R("list_move_to_index", lambda: ls.move_to_index(1))
R("list_move_foreground", lambda: ls.move_foreground())
R("list_move_background", lambda: ls.move_background())

# Menu
mn = m5ui.M5Menu(x=5, y=500, w=250, h=120, page_name="Main", parent=page0)
R("menu_add_label", lambda: mn.add_label("L1"))
R("menu_add_switch", lambda: mn.add_switch("S1", w=60, h=25, bg_c=0xE7E3E7,
    bg_c_checked=0x0288FB, circle_c=0xFFFFFF) and "sw")
R("menu_set_page", lambda: mn.set_page(mn.main_page))
R("menu_set_mode_header", lambda: mn.set_mode_header(1))
R("menu_set_size", lambda: mn.set_size(260, 130))

# Msgbox / Win
mb = m5ui.M5Msgbox(title="Box", x=20, y=20, w=300, h=160, parent=page0)
R("msgbox_add_text", lambda: mb.add_text("body"))
R("msgbox_add_button", lambda: mb.add_button(text="OK", option="footer") and "btn")
R("msgbox_add_close_button", lambda: mb.add_close_button())
R("msgbox_set_style_text_font", lambda: mb.set_style_text_font(lv.font_montserrat_24, 0))
R("msgbox_set_text_color", lambda: mb.set_text_color(0xFFFFFF, 255, 0))
R("msgbox_set_bg_color", lambda: mb.set_bg_color(0x222222, 255, 0))
R("msgbox_set_long_mode", lambda: mb.set_long_mode(lv.LABEL.LONG.WRAP))
R("msgbox_set_style_radius", lambda: mb.set_style_radius(10, 0))
R("msgbox_add_event_cb", lambda: mb.add_event_cb(lambda e: None, lv.EVENT.CLICKED, None))
wn = m5ui.M5Win(x=20, y=20, w=300, h=160, parent=page0)
R("win_add_title", lambda: wn.add_title("Title"))
R("win_add_text", lambda: wn.add_text("body", x=0, y=0))
R("win_add_button_icon", lambda: wn.add_button(icon=lv.SYMBOL.LEFT, w=40))
R("win_add_button_text", lambda: wn.add_button(text="M5"))
R("win_set_style_radius", lambda: wn.set_style_radius(10, 0))
R("win_add_event_cb", lambda: wn.add_event_cb(lambda e: None, lv.EVENT.CLICKED, None))

# TabView
tv = m5ui.M5TabView(x=0, y=0, w=400, h=300, bar_size=50, bar_pos=lv.DIR.TOP, parent=page0)
R("tab_add", lambda: tv.add_tab("T1") and "t")
t2 = tv.add_tab("T2")
R("tab_rename", lambda: tv.rename_tab(1, "Renamed"))
R("tab_get_active", lambda: tv.get_tab_active())
R("tab_bar_bottom", lambda: m5ui.M5TabView(x=0, y=0, w=400, h=300, bar_size=50,
    bar_pos=lv.DIR.BOTTOM, parent=page0) and "made")

# Page
R("page_bg_color", lambda: page0.set_bg_color(0x202020, 255, 0))
R("page_screen_load", lambda: page0.screen_load())
R("page_add_event_cb", lambda: page0.add_event_cb(lambda e: None, lv.EVENT.CLICKED, None))
R("page_set_style_radius", lambda: page0.set_style_radius(5, 0))
print("B3_RESULT")
for k,v in out: print("  ", k, "=", v)
print("B3_DONE")

print("SPLIT_RESULT")
for k,v in out: print("  ", k, "=", v)
print("SPLIT_DONE")
