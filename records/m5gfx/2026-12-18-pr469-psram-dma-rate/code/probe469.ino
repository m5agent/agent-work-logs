// M5GFX PR #469 probe: Bus_SPI PSRAM DMA / CPU path selection and output.
// Board: M5CoreS3 (ESP32-S3, 16 MB flash, 8 MB quad PSRAM @ 80 MHz), Arduino-ESP32 3.3.13.
// Uses M5Unified 0.3.1 + M5GFX at the selected revision.
#include <M5Unified.h>
#include <esp_heap_caps.h>
#include <lgfx/v1/platforms/esp32/Bus_SPI.hpp>

// Non-standard access to the private inline rate getter (no library source change).
#ifndef PROBE_BASE
template <typename Tag, typename Tag::type M>
struct PrivateRob { friend typename Tag::type get(Tag) { return M; } };
struct BusRateTag {
  using type = bool (lgfx::v1::Bus_SPI::*)() const;
  friend type get(BusRateTag);
};
template struct PrivateRob<BusRateTag, &lgfx::v1::Bus_SPI::use_psram_dma>;
#endif

static lgfx::v1::Bus_SPI* spi_bus = nullptr;
static int rate_ok()
{
#ifdef PROBE_BASE
  return -1;
#else
  return (spi_bus && (spi_bus->*get(BusRateTag{}))()) ? 1 : 0;
#endif
}

static M5Canvas sprite(&M5.Display);   // 120x120 RGB565, PSRAM
static M5Canvas small_pat(&M5.Display); // 20x10 RGB565, internal, for pattern bytes

static void make_sprite(void)
{
  sprite.setColorDepth(16);
  sprite.setPsram(true);
  void* p = sprite.createSprite(120, 120);
  bool ext = p && esp_ptr_external_ram(p);
  Serial.printf("SPRITE ptr=%p ext=%d size=%u psram_total=%u\n", p, ext ? 1 : 0,
                (unsigned)sprite.width() * sprite.height() * 2,
                (unsigned)heap_caps_get_total_size(MALLOC_CAP_SPIRAM));
  sprite.fillRect(0, 0, 60, 60, TFT_RED);
  sprite.fillRect(60, 0, 60, 60, TFT_GREEN);
  sprite.fillRect(0, 60, 60, 60, TFT_BLUE);
  sprite.fillRect(60, 60, 60, 60, TFT_YELLOW);
}

static void path_line(const char* tag)
{
  // startWrite/endWrite performs beginTransaction, which updates the rate decision.
  M5.Display.startWrite();
  Serial.printf("PATH %s clk=%u psram_dma=%d\n", tag, (unsigned)spi_bus->getClock(), rate_ok());
  M5.Display.endWrite();
}

static void hold_frame(const char* marker)
{
  M5.Display.waitDMA();
  Serial.printf("%s\n", marker);
  Serial.flush();
  delay(1600);
}

static void fill_pattern_bytes(uint8_t* dst, uint32_t bytes, uint16_t color)
{
  small_pat.fillScreen(color);
  const uint8_t* src = (const uint8_t*)small_pat.getBuffer();
  for (uint32_t i = 0; i < bytes; ++i) dst[i] = src[i % (20 * 10 * 2)];
}

void setup(void)
{
  Serial.begin(115200);
  delay(1500);
  Serial.printf("PROBE469 start reset=%d\n", (int)esp_reset_reason());
#ifdef CONFIG_SPIRAM_MODE_QUAD
  #ifdef CONFIG_SPIRAM_SPEED
  Serial.printf("CFG mode_quad=1 speed=%d\n", (int)CONFIG_SPIRAM_SPEED);
  #else
  Serial.println("CFG mode_quad=1 speed_undef=1");
  #endif
#else
  Serial.println("CFG mode_quad=0");
#endif
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.printf("DISPLAY board=%d w=%u h=%u depth=%u clock=%u\n", (int)M5.Display.getBoard(),
                (unsigned)M5.Display.width(), (unsigned)M5.Display.height(),
                (unsigned)M5.Display.getColorDepth(), (unsigned)M5.Display.getPanel()->getBus()->getClock());
  auto* bus = M5.Display.getPanel()->getBus();
  if (bus->busType() != lgfx::bus_type_t::bus_spi) {
    Serial.println("ERROR not_spi_bus");
    Serial.flush();
    return;
  }
  spi_bus = static_cast<lgfx::v1::Bus_SPI*>(bus);

  small_pat.setColorDepth(16);
  small_pat.setPsram(false);
  if (!small_pat.createSprite(20, 10)) { Serial.println("ERROR small_pat"); Serial.flush(); return; }
  make_sprite();

  // ---- Case 1: full 120x120 PSRAM sprite, pushSprite at 80 MHz ----
  spi_bus->setClock(80000000);
  path_line("A_80");
  M5.Display.fillScreen(TFT_BLACK);
  sprite.pushSprite(100, 60);
  hold_frame("CASE_A_80");

  // ---- Case 2: full 120x120 PSRAM sprite, pushSprite at 40 MHz ----
  spi_bus->setClock(40000000);
  path_line("B_40");
  M5.Display.fillScreen(TFT_BLACK);
  sprite.pushSprite(100, 60);
  hold_frame("CASE_B_40");

  // ---- Case 3: PSRAM sprite partly off-screen (row-wise DMA queue), 80 MHz ----
  spi_bus->setClock(80000000);
  path_line("C_80");
  M5.Display.fillScreen(TFT_BLACK);
  sprite.pushSprite(-10, 80);
  hold_frame("CASE_C_80_clip");

  // ---- Case 4: PSRAM sprite partly off-screen, 40 MHz ----
  spi_bus->setClock(40000000);
  path_line("D_40");
  M5.Display.fillScreen(TFT_BLACK);
  sprite.pushSprite(-10, 80);
  hold_frame("CASE_D_40_clip");

  // Allocate a 400-byte PSRAM buffer and the internal getDMABuffer() buffer.
  uint8_t* psbuf = (uint8_t*)heap_caps_malloc(400, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  uint8_t* dmabuf = nullptr;
  M5.Display.startWrite();
  dmabuf = spi_bus->getDMABuffer(400);
  M5.Display.endWrite();
  Serial.printf("BUF ps=%p ps_ext=%d dma=%p dma_ext=%d\n", psbuf,
                psbuf && esp_ptr_external_ram(psbuf) ? 1 : 0, dmabuf,
                dmabuf && esp_ptr_external_ram(dmabuf) ? 1 : 0);

  // ---- Case 5: mixed DMA queue (PSRAM then getDMABuffer) at 80 MHz ----
  fill_pattern_bytes(psbuf, 400, TFT_RED);
  fill_pattern_bytes(dmabuf, 400, TFT_GREEN);
  spi_bus->setClock(80000000);
  path_line("E_80");
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.startWrite();
  M5.Display.setWindow(40, 40, 59, 59);
  spi_bus->addDMAQueue(psbuf, 400);
  spi_bus->addDMAQueue(dmabuf, 400);
  spi_bus->execDMAQueue();
  M5.Display.waitDMA();
  M5.Display.endWrite();
  hold_frame("CASE_E_80_mixed");

  // ---- Case 6: mixed DMA queue at 40 MHz ----
  spi_bus->setClock(40000000);
  path_line("F_40");
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.startWrite();
  M5.Display.setWindow(40, 40, 59, 59);
  spi_bus->addDMAQueue(psbuf, 400);
  spi_bus->addDMAQueue(dmabuf, 400);
  spi_bus->execDMAQueue();
  M5.Display.waitDMA();
  M5.Display.endWrite();
  hold_frame("CASE_F_40_mixed");

  // ---- Case 7: queue built at 40 MHz, then executed after setClock(80) ----
  fill_pattern_bytes(psbuf, 400, TFT_BLUE);
  fill_pattern_bytes(dmabuf, 400, TFT_YELLOW);
  spi_bus->setClock(40000000);
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.startWrite();
  M5.Display.setWindow(40, 40, 59, 59);
  Serial.printf("PATH G_BUILD clk=%u psram_dma=%d\n", (unsigned)spi_bus->getClock(), rate_ok());
  spi_bus->addDMAQueue(psbuf, 400);
  spi_bus->addDMAQueue(dmabuf, 400);
  M5.Display.endWrite();            // transaction closes with descriptors queued
  spi_bus->setClock(80000000);
  M5.Display.startWrite();          // beginTransaction at 80 MHz updates the rate decision
  Serial.printf("PATH G_RUN clk=%u psram_dma=%d\n", (unsigned)spi_bus->getClock(), rate_ok());
  spi_bus->execDMAQueue();
  M5.Display.waitDMA();
  M5.Display.endWrite();
  hold_frame("CASE_G_queue_raise");

  // ---- Case 8: short PSRAM write (<1024 B) via pushSprite at 80 MHz ----
  M5Canvas tiny(&M5.Display);
  tiny.setColorDepth(16);
  tiny.setPsram(true);
  tiny.createSprite(10, 10);
  Serial.printf("TINY ptr=%p ext=%d\n", tiny.getBuffer(),
                tiny.getBuffer() && esp_ptr_external_ram(tiny.getBuffer()) ? 1 : 0);
  tiny.fillScreen(TFT_MAGENTA);
  Serial.println("PROBE_DONE");
  Serial.flush();
}

void loop(void) { delay(1000); }
