#include <Arduino.h>
#include <Wire.h>
#include <Unit_Sonic.h>

void setup() {
    Serial0.begin(115200);
    SONIC_I2C sensor;
    Serial0.printf("SONIC start size=%u sda=%u scl=%u\n", (unsigned)sizeof(sensor), SDA, SCL);
    sensor.begin();
    Serial0.printf("SONIC default requested=200000 readback=%lu\n", (unsigned long)Wire.getClock());
    Wire.end();
    const uint32_t rates[] = {0, 1, 255, 256, 1000, 10000, 100000, 200000, 400000, 1000000, 1000001, 0xffffffffUL};
    for (const uint32_t hz : rates) {
        sensor.begin(&Wire, 0x57, SDA, SCL, hz);
        uint32_t actual = Wire.getClock();
        bool stopped = Wire.end();
        Serial0.printf("SONIC fresh request=%lu readback=%lu stopped=%d\n",
                       (unsigned long)hz, (unsigned long)actual, stopped);
    }
    bool active = Wire.begin((int)SDA, (int)SCL, (uint32_t)400000);
    sensor.begin(&Wire, 0x57, SDA, SCL, 100000);
    Serial0.printf("SONIC shared opened=%d requested=100000 readback=%lu\n", active, (unsigned long)Wire.getClock());
    bool selected = Wire.setClock(100000);
    Serial0.printf("SONIC explicit set=%d readback=%lu\n", selected, (unsigned long)Wire.getClock());
    Wire.end();
    Serial0.println("SONIC done");
}
void loop() { delay(1000); }
