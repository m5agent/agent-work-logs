import M5
from M5 import *
import m5ui, lvgl as lv
import time
print("C2_START")
M5.begin()
m5ui.init()
out=[]
def R(k, fn):
    try:
        v = fn(); out.append((k, "OK" if v is None else "OK:"+str(v)))
    except Exception as e:
        out.append((k, "FAIL "+repr(e)))
print("C2_TIMER_FUNCS", [n for n in dir(lv) if "timer" in n])
print("C2_GROUP_FUNCS", [n for n in dir(lv) if n.startswith("group")])
print("C2_INDEV_FUNCS", [n for n in dir(lv) if n.startswith("indev")])
print("C2_ANIM_T_METHODS", sorted([n for n in dir(lv.anim_t) if not n.startswith("_")]))
print("C2_ANIM_TIMELINE_METHODS", sorted([n for n in dir(lv.anim_timeline_t) if not n.startswith("_")]))

scr = lv.screen_active()
# ---- flex layout ----
flex = lv.obj(scr)
flex.set_size(400, 150)
flex.set_pos(20, 20)
R("flex_set_flow", lambda: flex.set_flex_flow(lv.FLEX_FLOW.ROW))
R("flex_set_align", lambda: flex.set_flex_align(lv.FLEX_ALIGN.SPACE_BETWEEN,
    lv.FLEX_ALIGN.CENTER, lv.FLEX_ALIGN.CENTER))
children = []
for i in range(3):
    c = lv.obj(flex); c.set_size(60, 60)
    c.set_style_bg_color(lv.color_hex(0xFF0000 + i * 0x100), 0)
    c.set_style_bg_opa(255, 0)
    children.append(c)
R("flex_child_count", lambda: flex.get_child_count())
R("flex_child_pos", lambda: [(c.get_x(), c.get_y()) for c in children])
R("flex_set_flex_grow", lambda: children[0].set_style_flex_grow(1, 0))
R("flex_set_flex_main_place", lambda: flex.set_style_flex_main_place(lv.FLEX_ALIGN.CENTER, 0))

# ---- grid layout ----
grid = lv.obj(scr)
grid.set_size(300, 150)
grid.set_pos(20, 200)
R("grid_set_dsc_array", lambda: grid.set_grid_dsc_array([lv.grid_fr(1), lv.grid_fr(2), lv.GRID_TEMPLATE_LAST],
                                                         [lv.grid_fr(1), lv.GRID_TEMPLATE_LAST]))
g1 = lv.obj(grid); g1.set_style_bg_opa(255, 0); g1.set_style_bg_color(lv.color_hex(0x00FF00), 0)
R("grid_cell_g1", lambda: g1.set_grid_cell(lv.GRID_ALIGN.STRETCH, 0, 1, lv.GRID_ALIGN.STRETCH, 0, 1))
g2 = lv.obj(grid); g2.set_style_bg_opa(255, 0); g2.set_style_bg_color(lv.color_hex(0x0000FF), 0)
R("grid_cell_g2", lambda: g2.set_grid_cell(lv.GRID_ALIGN.STRETCH, 1, 1, lv.GRID_ALIGN.STRETCH, 0, 2))
R("grid_child_count", lambda: grid.get_child_count())

# ---- animation ----
box = lv.obj(scr)
box.set_size(40, 40)
box.set_pos(10, 400)
box.set_style_bg_color(lv.color_hex(0xFF00FF), 0)
box.set_style_bg_opa(255, 0)
state = {"x": 0}
def anim_cb(a, v):
    state["x"] = v
    try:
        box.set_x(v)
    except Exception:
        pass
a = lv.anim_t()
R("anim_set_var", lambda: a.set_var(state))
R("anim_set_values", lambda: a.set_values(0, 200))
R("anim_set_time", lambda: a.set_time(300))
R("anim_set_exec_cb", lambda: a.set_custom_exec_cb(lambda *args: None))
R("anim_set_path", lambda: a.set_path_cb(lv.anim_t.path_ease_in_out))
R("anim_set_repeat", lambda: a.set_repeat_count(0))
R("anim_start", lambda: a.start())
R("anim_count_running", lambda: lv.anim_count_running())
for _ in range(8):
    try:
        lv.timer_handler()
    except Exception:
        pass
    time.sleep_ms(60)
R("anim_after_run", lambda: lv.anim_count_running())
R("anim_get_timer", lambda: lv.anim_get_timer() is not None)
R("anim_delete_all", lambda: lv.anim_delete_all())
R("anim_refr_now", lambda: lv.anim_refr_now())

# ---- anim timeline ----
R("anim_timeline_create", lambda: lv.anim_timeline_create())

# ---- group ----
R("group_create", lambda: lv.group_create())
grp = lv.group_create()
R("group_add_obj", lambda: grp.add_obj(children[0]) if hasattr(grp, "add_obj") else "n/a")
R("group_get_count", lambda: grp.get_count() if hasattr(grp, "get_count") else "n/a")
R("group_focus_obj", lambda: grp.focus_obj(children[0]) if hasattr(grp, "focus_obj") else "n/a")
R("group_methods", lambda: sorted([n for n in dir(grp) if not n.startswith("_")])[:25])

# ---- indev ----
R("indev_active", lambda: lv.indev_active() is not None)
R("indev_methods", lambda: sorted([n for n in dir(lv.indev_active()) if not n.startswith("_")])[:25] if lv.indev_active() else "none")

# ---- screens ----
R("screen_active", lambda: lv.screen_active() is not None)
R("screen_load", lambda: lv.screen_load(scr))
R("screen_load_anim", lambda: lv.screen_load_anim(scr, lv.SCR_LOAD_ANIM.FADE_ON, 200, 0, False))

print("C2_RESULT")
for k,v in out: print("  ", k, "=", v)
print("C2_DONE")
