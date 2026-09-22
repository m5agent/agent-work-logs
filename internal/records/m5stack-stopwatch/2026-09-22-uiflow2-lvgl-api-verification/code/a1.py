import M5
from M5 import *
print("A1_START")
M5.begin()
D = M5.Display
try:
    names = sorted([n for n in dir(M5.Lcd.FONTS) if not n.startswith("_")])
except Exception as e:
    names = []
    print("A1_FONTS_DIR_FAIL", repr(e))
print("A1_FONT_NAMES", names)
for n in names:
    try:
        f = getattr(M5.Lcd.FONTS, n)
        D.setFont(f)
        w = D.textWidth("Ag8")
        h = D.fontHeight()
        D.fillScreen(0x000000)
        D.setTextColor(0xFFFFFF, 0x000000)
        D.drawString("Ag8", 5, 40)
        print("A1_FONT_OK", n, w, h)
    except Exception as e:
        print("A1_FONT_FAIL", n, repr(e))

# CJK rendering with the three CJK fonts
for n, txt in (("AlibabaPuHuiTiCN24", "中文测试"), ("AlibabaSansJA24", "日本語"),
               ("AlibabaSansKR24", "한국어"), ("EFontCN24", "中文")):
    try:
        D.setFont(getattr(M5.Lcd.FONTS, n))
        D.fillScreen(0x000000)
        D.setTextColor(0xFFFFFF, 0x000000)
        D.drawString(txt, 10, 60)
        print("A1_CJK_OK", n, D.textWidth(txt), txt)
    except Exception as e:
        print("A1_CJK_FAIL", n, repr(e))

# text helpers
for fn in ("drawString", "drawCenterString", "drawRightString"):
    try:
        D.fillScreen(0x000000)
        D.setTextColor(0x00FF00, 0x000000)
        getattr(D, fn)("Ctr", 234, 100)
        print("A1_TEXT_FN_OK", fn)
    except Exception as e:
        print("A1_TEXT_FN_FAIL", fn, repr(e))
print("A1_DONE")
