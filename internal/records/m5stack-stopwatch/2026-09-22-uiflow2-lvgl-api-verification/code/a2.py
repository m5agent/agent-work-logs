import M5
from M5 import *
print("A2_START")
M5.begin()
D = M5.Display
meths = sorted([n for n in dir(D) if not n.startswith("_")])
print("A2_DISPLAY_N", len(meths))
print("A2_DISPLAY_METHODS", meths)

# rotation matrix
for r in (0, 1, 2, 3):
    try:
        D.setRotation(r)
        print("A2_ROT", r, D.getRotation(), D.width(), D.height())
    except Exception as e:
        print("A2_ROT_FAIL", r, repr(e))
D.setRotation(0)

# color depth
for depth in (16, 8, 24, 16):
    try:
        D.setColorDepth(depth)
        print("A2_DEPTH_OK", depth, D.getColorDepth())
    except Exception as e:
        print("A2_DEPTH_FAIL", depth, repr(e))
try:
    D.setColorDepth(16)
except Exception:
    pass

# brightness
for path in ("M5.Display.setBrightness", "M5.Lcd.setBrightness", "Widgets.setBrightness"):
    try:
        if path == "M5.Display.setBrightness":
            D.setBrightness(120)
        elif path == "M5.Lcd.setBrightness":
            M5.Lcd.setBrightness(120)
        else:
            Widgets.setBrightness(120)
        print("A2_BRIGHT_OK", path)
    except Exception as e:
        print("A2_BRIGHT_FAIL", path, repr(e))
try:
    D.setBrightness(255)
except Exception:
    pass

# text controls
for name, fn in (("setTextSize", lambda: D.setTextSize(2)),
                 ("setTextScroll", lambda: D.setTextScroll(True)),
                 ("setCursor", lambda: D.setCursor(10, 20)),
                 ("getCursor", lambda: D.getCursor())):
    try:
        print("A2_" + name, fn())
    except Exception as e:
        print("A2_" + name + "_FAIL", repr(e))
try:
    print("A2_TEXTWRAP", D.setTextWrap(True))
except Exception as e:
    print("A2_TEXTWRAP_FAIL", repr(e))

# canvas depths
for bpp in (2, 8, 16, 24):
    try:
        c = D.newCanvas(80, 40, bpp, False)
        c.fillScreen(0x123456)
        c.drawString("Cv", 3, 3)
        D.pushImage(c, 20, 300)
        print("A2_CANVAS_OK", bpp, type(c).__name__)
    except Exception as e:
        print("A2_CANVAS_FAIL", bpp, repr(e))

# pixel readback
try:
    D.fillScreen(0x000000)
    D.drawPixel(100, 100, 0xFF0000)
    print("A2_GETPIXEL", hex(D.getPixel(100, 100)))
except Exception as e:
    print("A2_GETPIXEL_FAIL", repr(e))
print("A2_DONE")
