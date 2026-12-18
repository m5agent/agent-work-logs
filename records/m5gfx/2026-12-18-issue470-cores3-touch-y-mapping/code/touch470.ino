// M5GFX #470 probe: CoreS3 FT6336U identity registers and touch raw/converted mapping.
// Build: M5GFX 0.3.1 (master 504242a) + M5Unified 0.3.1, m5stack:esp32:m5stack_cores3
#include <M5Unified.h>

static void print_id() {
  lgfx::i2c::init(I2C_NUM_1, 12, 11);
  lgfx::i2c::writeRegister8(I2C_NUM_1, 0x38, 0x00, 0x00, 0, 400000);
  auto cipher = lgfx::i2c::readRegister8(I2C_NUM_1, 0x38, 0xA3, 400000);
  auto firmid = lgfx::i2c::readRegister8(I2C_NUM_1, 0x38, 0xA6, 400000);
  auto vendid = lgfx::i2c::readRegister8(I2C_NUM_1, 0x38, 0xA8, 400000);
  Serial.printf("ID CIPHER=0x%02x FIRMID=0x%02x VENDID=0x%02x\n",
                cipher.has_value() ? cipher.value() : 0xFF,
                firmid.has_value() ? firmid.value() : 0xFF,
                vendid.has_value() ? vendid.value() : 0xFF);
  uint8_t burst[6] = {0};
  lgfx::i2c::writeRegister8(I2C_NUM_1, 0x38, 0x00, 0x00, 0, 400000);
  lgfx::i2c::readRegister(I2C_NUM_1, 0x38, 0xA3, burst, 6, 400000);
  Serial.printf("IDBURST %02x %02x %02x %02x %02x %02x\n",
                burst[0], burst[1], burst[2], burst[3], burst[4], burst[5]);
  auto* t = M5.Display.touch();
  if (t) {
    auto c = t->config();
    Serial.printf("CFG addr=0x%02x x_min=%u x_max=%u y_min=%u y_max=%u offset_rotation=%u\n",
                  (unsigned)c.i2c_addr, (unsigned)c.x_min, (unsigned)c.x_max,
                  (unsigned)c.y_min, (unsigned)c.y_max, (unsigned)c.offset_rotation);
  } else {
    Serial.println("CFG touch=null");
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  delay(300);
  Serial.printf("PROBE_START board=%d w=%d h=%d\n", (int)M5.getBoard(),
                (int)M5.Display.width(), (int)M5.Display.height());
  print_id();
  Serial.flush();

  M5.Display.fillScreen(TFT_BLACK);
  for (int y = 0; y < 240; y += 20) {
    M5.Display.drawFastHLine(0, y, 320, TFT_DARKGREY);
    M5.Display.drawString(String(y), 280, y + 2);
  }
  for (int x = 0; x < 320; x += 40) {
    M5.Display.drawFastVLine(x, 0, 240, TFT_DARKGREY);
  }
  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.drawString("touch470 probe", 8, 8);
  M5.Display.display();
  Serial.println("DRAWN");
  Serial.flush();
}

void loop() {
  M5.update();
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 100) { delay(5); return; }
  last = now;

  m5gfx::touch_point_t raw[1];
  uint_fast8_t rc = M5.Display.getTouchRaw(raw, 1);
  int16_t cx = -1, cy = -1;
  uint_fast8_t cc = M5.Display.getTouch(&cx, &cy, 0);
  if (rc || cc) {
    Serial.printf("TP ms=%lu rawcount=%u raw=%d,%d convcount=%u conv=%d,%d\n",
                  (unsigned long)now, (unsigned)rc, raw[0].x, raw[0].y,
                  (unsigned)cc, cx, cy);
    Serial.flush();
  }
}
