#include <M5Unified.h>
#include <M5GFX.h>

static_assert(M5UNIFIED_VERSION_MAJOR == 0, "major");
static_assert(M5UNIFIED_VERSION_MINOR == 3, "minor");
static_assert(M5UNIFIED_VERSION_PATCH == 3, "patch");

void setup() {
  Serial.begin(115200);
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.printf("M5UNIFIED_VERSION=%d.%d.%d display=%dx%d\n",
                M5UNIFIED_VERSION_MAJOR, M5UNIFIED_VERSION_MINOR, M5UNIFIED_VERSION_PATCH,
                (int)M5.Display.width(), (int)M5.Display.height());
}

void loop() {
  delay(1000);
}
