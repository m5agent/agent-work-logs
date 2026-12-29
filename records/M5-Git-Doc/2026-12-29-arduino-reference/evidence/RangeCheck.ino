#include <Arduino.h>
#include <Wire.h>
#include <M5UnitUnified.h>
#include <M5UnitUnifiedTOF.h>

m5::unit::UnitUnified units;
m5::unit::UnitToF4M tof;
bool started = false;

void setup() {
    Serial.begin(115200);
    started = Wire.begin(21, 22, 400000) && units.add(tof, Wire) && units.begin();
    if (!started) Serial.println("ToF4M init failed");
}

void loop() {
    if (started) {
        units.update();
        while (tof.available()) {
            if (tof.valid()) {
                Serial.printf("%d mm\n", tof.range());
            } else {
                Serial.printf("status %u\n", static_cast<unsigned>(tof.range_status()));
            }
            tof.discard();
        }
    }
    delay(5);
}
