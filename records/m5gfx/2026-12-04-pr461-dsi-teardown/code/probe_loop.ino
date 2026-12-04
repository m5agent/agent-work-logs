// M5GFX PR #461 probe: repeated create/draw/destroy cycles on Tab5, 2 DPI buffers.
#include <M5GFX.h>
#include <lgfx/v1/platforms/esp32p4/Panel_DSI.hpp>

void setup(void)
{
  Serial.begin(115200);
  delay(1500);
  const size_t boot = ESP.getFreePsram();
  Serial.printf("BOOT free=%u heap=%u\n", (unsigned)boot, (unsigned)ESP.getFreeHeap());
  Serial.flush();

  for (int i = 1; i <= 4; ++i) {
    auto* d = new M5GFX();
    d->setBufferCount(2);
    const bool ok = d->init();
    const size_t free_now = ESP.getFreePsram();
    auto* p = ok ? static_cast<lgfx::Panel_DSI*>(d->getPanel()) : nullptr;
    Serial.printf("CYCLE %d init=%d free=%u used=%ld heap=%u inst=%p self=%p handle=%p b0=%p b1=%p\n",
                  i, ok, (unsigned)free_now, (long)boot - (long)free_now,
                  (unsigned)ESP.getFreeHeap(), (void*)M5GFX::getInstance(), (void*)d,
                  p ? p->getPanelHandle() : nullptr,
                  p ? p->getBuffer(0) : nullptr,
                  p ? p->getBuffer(1) : nullptr);
    if (!ok) { Serial.println("CYCLE_FAIL"); break; }
    d->fillScreen((i & 1) ? 0xF800 : 0x07E0);
    d->display();
    Serial.printf("CYCLE_FRAME %d first=%04x\n", i,
                  static_cast<uint16_t*>(p->getBuffer(0))[0]);
    Serial.flush();
    delay(1200);
    delete d;
    Serial.printf("CYCLE_FREE %d free=%u heap=%u\n", i, (unsigned)ESP.getFreePsram(), (unsigned)ESP.getFreeHeap());
    Serial.flush();
    delay(600);
  }
  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(4000);
}

void loop(void) { delay(1000); }
