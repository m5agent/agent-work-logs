// RX8130 weekday encoding probe for M5StamPLC library v1.2.1 (src/utils/rx8130).
// Exercises the library's own RX8130_Class on a virtual StamPLC (esp32sim).
#include <M5Unified.h>
#include "src/pin_config.h"
#include "src/rx8130/rx8130.h"

static RX8130_Class rtc;

static void report(const char* tag)
{
    struct tm t = {};
    uint8_t raw = rtc.readRegister8(0x13);  // RX8130_REG_WDAY
    rtc.getTime(&t);
    Serial.printf("[%s] WDAY_REG=0x%02X tm_wday=%d clock=%04d-%02d-%02d %02d:%02d:%02d\n",
                  tag, raw, t.tm_wday, t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                  t.tm_hour, t.tm_min, t.tm_sec);
}

static void setProbeTime(int wday)
{
    struct tm t = {};
    t.tm_sec  = 50;
    t.tm_min  = 59;
    t.tm_hour = 23;
    t.tm_mday = 1;
    t.tm_mon  = 0;
    t.tm_year = 126;  // setTime() subtracts 100 -> 26
    t.tm_wday = wday;
    rtc.setTime(&t);
}

static bool waitRollover(uint8_t start_raw, int timeout_ms)
{
    for (int i = 0; i < timeout_ms / 200; ++i) {
        delay(200);
        if (rtc.readRegister8(0x13) != start_raw) return true;
    }
    return false;
}

void setup()
{
    Serial.begin(115200);
    delay(300);
    Serial.println();
    Serial.println("=== rx8130 wday probe (M5StamPLC 1.2.1) ===");

    m5::In_I2C.release();
    bool bus_ok = m5::In_I2C.begin(I2C_NUM_0, STAMPLC_PIN_I2C_INTER_SDA, STAMPLC_PIN_I2C_INTER_SCL);
    Serial.printf("i2c_begin=%d rtc_present=%d\n", bus_ok, rtc.begin());
    rtc.initBat();
    rtc.disableIrq();
    rtc.clearIrqFlags();

    // Phase A: reporter's exact path, tm_wday = 5 (Friday).
    setProbeTime(5);
    report("A after set(wday=5)");
    uint8_t raw_a = rtc.readRegister8(0x13);
    bool rolled_a = waitRollover(raw_a, 45000);
    report(rolled_a ? "A after midnight" : "A rollover timeout");

    // Phase B: same clock, but write the datasheet one-hot value for Friday (0x20).
    setProbeTime(5);
    rtc.writeRegister8(0x13, 0x20);
    report("B after one-hot write(0x20)");
    bool rolled_b = waitRollover(0x20, 45000);
    report(rolled_b ? "B after midnight" : "B rollover timeout");

    Serial.println("=== probe done ===");
}

void loop()
{
    delay(1000);
}
