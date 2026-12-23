#include <M5GFX.h>

static_assert(LGFX_VERSION_MAJOR == 1, "LGFX major");
static_assert(LGFX_VERSION_MINOR == 3, "LGFX minor");
static_assert(LGFX_VERSION_PATCH == 2, "LGFX patch");

M5GFX display;

void setup() {
  Serial.begin(115200);
  display.begin();
  Serial.printf("M5GFX %s / LGFX %d.%d.%d\n", "0.3.2", LGFX_VERSION_MAJOR, LGFX_VERSION_MINOR, LGFX_VERSION_PATCH);
}

void loop() {}
