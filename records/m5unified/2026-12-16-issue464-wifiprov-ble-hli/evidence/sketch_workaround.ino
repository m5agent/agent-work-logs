#include <esp32-hal-alloc-ble-mem.h>
#include <WiFiProv.h>
#include <WiFi.h>

const char *pop          = "M5S3-2026";
const char *service_name = "PROV_M5S3_TEST";

uint8_t uuid[16] = {
    0xb4, 0xdf, 0x5a, 0x1c, 0x3f, 0x6b, 0xf4, 0xbf,
    0xea, 0x4a, 0x82, 0x03, 0x04, 0x90, 0x1a, 0x02
};

void SysProvEvent(arduino_event_t *sys_event) {
    if (sys_event->event_id == ARDUINO_EVENT_PROV_START) {
        Serial.println("[BLE] Provisioning started.");
    }
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("\n[INIT] Starting minimal WiFiProv BLE test...");

    WiFi.onEvent(SysProvEvent);

    WiFiProv.beginProvision(
        NETWORK_PROV_SCHEME_BLE,
        NETWORK_PROV_SCHEME_HANDLER_FREE_BLE,
        NETWORK_PROV_SECURITY_1,
        pop,
        service_name,
        NULL,
        uuid,
        true
    );
}

void loop() {
    delay(100);
}
