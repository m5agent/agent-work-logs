import sys
import M5
from M5 import *
print("PROBE_START")
M5.begin()
print("SYS_VERSION", getattr(sys, "version", None))
print("SYS_IMPL", getattr(sys, "implementation", None))
print("BOARD_ID", M5.getBoard())
print("FW_VER", getattr(M5, "VERSION", None))
import lvgl as lv
print("LVGL_TYPE", type(lv.version_major))
try:
    print("LVGL_VER", lv.version_major(), lv.version_minor(), lv.version_patch())
except Exception as e:
    print("LVGL_VER_FAIL", repr(e))
import m5ui
print("M5UI_CLASSES", sorted([n for n in dir(m5ui) if n.startswith("M5")]))
print("M5UI_FUNCS", sorted([n for n in dir(m5ui) if not n.startswith("_") and not n.startswith("M5")]))
print("LVGL_FONTS", sorted([n for n in dir(lv) if n.startswith("font_") or n.startswith("Alibaba")]))
import os
print("FLASH_ROOT", os.listdir("/flash"))
try:
    import uos
    print("UOS_OK")
except Exception as e:
    print("UOS_FAIL", repr(e))
print("PROBE_DONE")
