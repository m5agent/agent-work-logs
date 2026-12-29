#pragma once
#include <cstdint>
struct TwoWire {
    uint32_t forwarded_hz = 0;
    void begin(int sda, int scl, uint32_t frequency) { forwarded_hz = frequency; }
    void beginTransmission(uint8_t) {}
    int endTransmission(bool = true) { return 0; }
    void write(uint8_t) {}
    void requestFrom(uint8_t, uint8_t) {}
    int read() {return 0;}
};
inline TwoWire Wire;
