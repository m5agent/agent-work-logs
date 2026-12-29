#include <M5Cardputer.h>
#ifndef USE_BACKSPACE
#define USE_BACKSPACE 0
#endif
String text;
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println();
    Serial.println("PROBE_START");
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);
    Serial.printf("PROBE_BOARD board=%d mode=%s\n", (int)M5.getBoard(),
                  USE_BACKSPACE ? "backspace" : "del");
}
void loop() {
    M5Cardputer.update();
    if (M5Cardputer.Keyboard.isChange()) {
        if (M5Cardputer.Keyboard.isPressed()) {
            Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();
            for (auto i : status.word) {
                text += i;
            }
#if USE_BACKSPACE
            if (status.backspace) {
                text.remove(text.length() - 1);
            }
#else
            if (status.del) {
                text.remove(text.length() - 1);
            }
#endif
            Serial.printf("PROBE_KEY word=");
            for (auto i : status.word) Serial.printf("%c", i);
            Serial.printf(" backspace=%d del=%d text=%s\n",
                          (int)status.backspace, (int)status.del, text.c_str());
        }
    }
    delay(10);
}
