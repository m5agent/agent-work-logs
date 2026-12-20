#include <M5Unified.h>
#include <math.h>

static constexpr size_t kSamples = 1024;
static int16_t bufA[kSamples];
static int16_t bufB[kSamples];
static volatile uint32_t cbCount = 0;
static volatile uint32_t cbBad = 0;
static volatile uint32_t queueOk = 0;
static volatile uint32_t queueFail = 0;
static volatile uint32_t lastCh = 255;
static volatile uint32_t firstCbMs = 0;
static volatile uint32_t lastCbMs = 0;
static volatile uint32_t cbSeq = 0;
static int16_t* const bufs[2] = { bufA, bufB };
static volatile uint32_t isPlayingMax = 0;

static void fill_buf(int16_t* b, uint32_t seq)
{
  for (size_t i = 0; i < kSamples; ++i) {
    float phase = 2.0f * (float)M_PI * 440.0f * (float)(seq * kSamples + i) / 44100.0f;
    b[i] = (int16_t)(12000.0f * sinf(phase));
  }
}

static void on_release(void* args, const void* data, uint8_t channel)
{
  (void)args;
  uint32_t now = millis();
  if (cbCount == 0) { firstCbMs = now; }
  lastCbMs = now;
  ++cbCount;
  lastCh = channel;
  int idx = (data == bufA) ? 0 : ((data == bufB) ? 1 : -1);
  if (idx < 0 || channel >= 8) { ++cbBad; return; }
  ++cbSeq;
  fill_buf(bufs[idx], cbSeq);
  if (M5.Speaker.playRaw(bufs[idx], kSamples, 44100, false, 1, channel, false)) {
    ++queueOk;
  } else {
    ++queueFail;
  }
}

void setup()
{
  Serial.begin(115200);
  delay(300);
  M5.begin();
  auto cfg = M5.Speaker.config();
  Serial.printf("CFG pin=%d bck=%d ws=%d mck=%d rate=%u stereo=%d i2s=%d\n",
                cfg.pin_data_out, cfg.pin_bck, cfg.pin_ws, cfg.pin_mck,
                (unsigned)cfg.sample_rate, (int)cfg.stereo, (int)cfg.i2s_port);
  M5.Speaker.setBufferReleaseCallback(nullptr, on_release);
  fill_buf(bufA, 0);
  fill_buf(bufB, 1);
  bool a = M5.Speaker.playRaw(bufA, kSamples, 44100, false, 1, 0, false);
  bool b = M5.Speaker.playRaw(bufB, kSamples, 44100, false, 1, 0, false);
  Serial.printf("PINGPONG_START a=%d b=%d playing=%u\n", (int)a, (int)b, (unsigned)M5.Speaker.isPlaying(0));
  uint32_t t0 = millis();
  while (millis() - t0 < 3000) {
    M5.update();
    uint32_t p = M5.Speaker.isPlaying(0);
    if (p > isPlayingMax) { isPlayingMax = p; }
    delay(2);
  }
  Serial.printf("PINGPONG_DONE cb=%lu bad=%lu qok=%lu qfail=%lu ch=%lu first=%lu last=%lu maxp=%lu playing=%u\n",
                (unsigned long)cbCount, (unsigned long)cbBad, (unsigned long)queueOk, (unsigned long)queueFail,
                (unsigned long)lastCh, (unsigned long)firstCbMs, (unsigned long)lastCbMs, (unsigned long)isPlayingMax,
                (unsigned)M5.Speaker.isPlaying(0));
  M5.Speaker.end();
  Serial.printf("PINGPONG_END ms=%lu\n", (unsigned long)millis());
}

void loop()
{
  delay(100);
}
