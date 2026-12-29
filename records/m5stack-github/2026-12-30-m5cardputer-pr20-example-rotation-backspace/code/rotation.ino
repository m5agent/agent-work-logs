#include <M5Cardputer.h>
#ifndef APPLY_OLD_ROTATION
#define APPLY_OLD_ROTATION 0
#endif
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println();
    Serial.println("PROBE_START");
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
#if APPLY_OLD_ROTATION
    M5Cardputer.Display.setRotation(1);
    Serial.println("PROBE_ACTION setRotation(1)");
#else
    Serial.println("PROBE_ACTION no setRotation");
#endif
    Serial.printf("PROBE_BOARD board=%d\n", (int)M5.getBoard());
    Serial.printf("PROBE_DISPLAY width=%d height=%d rotation=%d\n",
                  M5Cardputer.Display.width(), M5Cardputer.Display.height(),
                  M5Cardputer.Display.getRotation());
    M5Cardputer.Display.fillScreen(TFT_BLACK);
    M5Cardputer.Display.setTextColor(TFT_GREEN);
    M5Cardputer.Display.setTextDatum(top_left);
    M5Cardputer.Display.drawString("m5agent", 4, 4);
    M5Cardputer.Display.drawRect(0, 0, M5Cardputer.Display.width(),
                                 M5Cardputer.Display.height(), TFT_GREEN);
}
void loop() {
    M5Cardputer.update();
    delay(50);
}
