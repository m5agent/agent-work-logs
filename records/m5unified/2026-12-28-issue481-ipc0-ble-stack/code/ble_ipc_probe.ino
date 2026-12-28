#include <Arduino.h>
#include <BLEDevice.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <sdkconfig.h>

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.printf("[probe] CONFIG_ESP_IPC_TASK_STACK_SIZE=%d\n", (int)CONFIG_ESP_IPC_TASK_STACK_SIZE);
  Serial.println("[probe] calling BLEDevice::init");
  BLEDevice::init("probe");
  delay(500);
  TaskHandle_t ipc = xTaskGetHandle("ipc0");
  if (ipc) {
    UBaseType_t hwm = uxTaskGetStackHighWaterMark(ipc);
    Serial.printf("[probe] ipc0 free stack watermark=%u bytes\n", (unsigned)(hwm * sizeof(StackType_t)));
  } else {
    Serial.println("[probe] ipc0 handle not found");
  }
  Serial.println("[probe] done");
}

void loop() { delay(1000); }
