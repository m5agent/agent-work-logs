#include <M5Unified.h>

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  Serial.printf("BOARD %d\n", (int)M5.getBoard());
  Serial.printf("DISP %d x %d\n", (int)M5.Display.width(), (int)M5.Display.height());
  Serial.printf("TOUCH %d\n", (int)M5.Touch.isEnabled());
  M5.setTouchButtonHeightByRatio(64);
  Serial.printf("BTNH %u\n", (unsigned)M5.getTouchButtonHeight());
  Serial.println("READY");
}

int lastA = -1, lastB = -1, lastC = -1;
int lastCount = -1;
void loop() {
  M5.update();
  int a = M5.BtnA.isPressed();
  int b = M5.BtnB.isPressed();
  int c = M5.BtnC.isPressed();
  if (a != lastA || b != lastB || c != lastC) {
    lastA = a; lastB = b; lastC = c;
    Serial.printf("BTN A=%d B=%d C=%d\n", a, b, c);
  }
  int n = M5.Touch.getCount();
  if (n != lastCount) {
    lastCount = n;
    if (n > 0) {
      auto raw = M5.Touch.getTouchPointRaw(0);
      auto& det = M5.Touch.getDetail(0);
      Serial.printf("TP n=%d raw=(%d,%d) disp=(%d,%d)\n", n, (int)raw.x, (int)raw.y, (int)det.x, (int)det.y);
    } else {
      Serial.println("TP n=0");
    }
  }
  delay(20);
}
