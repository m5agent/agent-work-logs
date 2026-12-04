// M5GFX PR #461 probe: destroy a Tab5 display, check PSRAM return and re-init.
// Target: M5Tab5 (ESP32-P4, ILI9881C) under Arduino-ESP32 3.3.13 / IDF 5.5.6.
#include <M5GFX.h>
#include <esp_heap_caps.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

#ifndef FB_COUNT
#define FB_COUNT 1
#endif

void setup(void)
{
  Serial.begin(115200);
  delay(1500);
  Serial.println("BOOT");
  Serial.flush();

  const size_t free_boot = ESP.getFreePsram();

  auto* d1 = new M5GFX();
  if (FB_COUNT > 1) { d1->setBufferCount(FB_COUNT); }
  const bool ok1 = d1->init();
  const size_t free_init1 = ESP.getFreePsram();
  auto* p1 = static_cast<lgfx::Panel_DSI*>(d1->getPanel());
  Serial.printf("INIT1 ok=%d req=%u count=%u board=%d free_boot=%u free=%u delta=%ld handle=%p b0=%p b1=%p\n",
                ok1, (unsigned)FB_COUNT,
                p1 ? (unsigned)p1->getBufferCount() : 0,
                (int)d1->getBoard(), (unsigned)free_boot, (unsigned)free_init1,
                (long)free_boot - (long)free_init1,
                p1 ? p1->getPanelHandle() : nullptr,
                p1 ? p1->getBuffer(0) : nullptr,
                p1 ? p1->getBuffer(1) : nullptr);
  if (!ok1) {
    Serial.println("INIT1_FAIL");
    Serial.flush();
    return;
  }

  d1->fillScreen(0xF800);           // red
  d1->display();
  Serial.printf("FRAME1 first=%04x\n", static_cast<uint16_t*>(p1->getBuffer(0))[0]);
  Serial.flush();
  delay(3000);

  delete d1;
  const size_t free_destroy = ESP.getFreePsram();
  Serial.printf("DESTROY1 freed=%ld free=%u\n",
                (long)free_init1 - (long)free_destroy, (unsigned)free_destroy);
  Serial.flush();
  delay(2500);

  auto* d2 = new M5GFX();
  if (FB_COUNT > 1) { d2->setBufferCount(FB_COUNT); }
  const bool ok2 = d2->init();
  const size_t free_init2 = ESP.getFreePsram();
  auto* p2 = ok2 ? static_cast<lgfx::Panel_DSI*>(d2->getPanel()) : nullptr;
  Serial.printf("INIT2 ok=%d count=%u board=%d free=%u handle=%p b0=%p\n",
                ok2, p2 ? (unsigned)p2->getBufferCount() : 0, (int)d2->getBoard(),
                (unsigned)free_init2, p2 ? p2->getPanelHandle() : nullptr,
                p2 ? p2->getBuffer(0) : nullptr);
  if (!ok2) {
    Serial.println("INIT2_FAIL");
    Serial.flush();
    return;
  }

  d2->fillScreen(0x07E0);           // green
  d2->display();
  Serial.printf("FRAME2 first=%04x\n", static_cast<uint16_t*>(p2->getBuffer(0))[0]);
  Serial.flush();
  delay(3000);

  d2->releaseBus();
  delete d2;
  Serial.println("RELEASE_BUS_DESTROY_OK");
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(5000);
}

void loop(void) { delay(1000); }
