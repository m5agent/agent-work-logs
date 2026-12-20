#include <M5Unified.h>
#include <math.h>

static constexpr size_t kBufCap = 2048;
static int16_t bufA[kBufCap];
static int16_t bufB[kBufCap];
static volatile uint32_t cbCount = 0;
static volatile uint32_t cbBad = 0;
static volatile uint32_t qOk = 0;
static volatile uint32_t qFail = 0;
static volatile uint32_t cbUs[300];
static volatile bool active = false;
static volatile size_t activeLen = 1024;
static volatile uint32_t targetCbs = 0;

static void fill_buf(int16_t* b, size_t len, uint32_t seq)
{
  for (size_t i = 0; i < len; ++i) {
    float phase = 2.0f * (float)M_PI * 440.0f * (float)(seq * len + i) / 44100.0f;
    b[i] = (int16_t)(12000.0f * sinf(phase));
  }
}

static void on_release(void* args, const void* data, uint8_t channel)
{
  (void)args;
  uint32_t n = cbCount;
  if (n < 300) { cbUs[n] = micros(); }
  ++cbCount;
  int idx = (data == bufA) ? 0 : ((data == bufB) ? 1 : -1);
  if (idx < 0 || channel >= 8) { ++cbBad; return; }
  if (!active || n + 1 >= targetCbs) { return; }
  int16_t* b = (idx == 0) ? bufA : bufB;
  size_t len = activeLen;
  fill_buf(b, len, n + 2);
  if (M5.Speaker.playRaw(b, len, 44100, false, 1, channel, false)) { ++qOk; }
  else { ++qFail; }
}

static void run_phase(const char* name, size_t len, uint32_t nTarget)
{
  M5.Speaker.stop(0);
  delay(120);
  active = false;
  cbCount = 0; cbBad = 0; qOk = 0; qFail = 0;
  activeLen = len;
  targetCbs = nTarget;
  fill_buf(bufA, len, 0);
  fill_buf(bufB, len, 1);
  active = true;
  bool a = M5.Speaker.playRaw(bufA, len, 44100, false, 1, 0, false);
  bool b = M5.Speaker.playRaw(bufB, len, 44100, false, 1, 0, false);
  uint32_t t0 = millis();
  while (cbCount < nTarget && millis() - t0 < 4000) { delay(1); }
  active = false;
  M5.Speaker.stop(0);
  uint32_t n = cbCount;
  uint64_t sum = 0; uint32_t cnt = 0; uint32_t minD = 0xFFFFFFFFu, maxD = 0;
  for (uint32_t i = 2; i < n && i < 300; ++i) {
    uint32_t d = cbUs[i] - cbUs[i-1];
    sum += d; ++cnt;
    if (d < minD) { minD = d; }
    if (d > maxD) { maxD = d; }
  }
  uint32_t avg = cnt ? (uint32_t)(sum / cnt) : 0;
  Serial.printf("PHASE %s len=%u cb=%lu target=%lu bad=%lu qok=%lu qfail=%lu avg_us=%lu min_us=%lu max_us=%lu play0=%u init=%d/%d\n",
                name, (unsigned)len, (unsigned long)n, (unsigned long)nTarget,
                (unsigned long)cbBad, (unsigned long)qOk, (unsigned long)qFail,
                (unsigned long)avg, (unsigned long)minD, (unsigned long)maxD,
                (unsigned)M5.Speaker.isPlaying(0), (int)a, (int)b);
}

void setup()
{
  Serial.begin(115200);
  delay(300);
  M5.begin();
  auto cfg = M5.Speaker.config();
  Serial.printf("CFG pin=%d rate=%u stereo=%d i2s=%d\n",
                cfg.pin_data_out, (unsigned)cfg.sample_rate, (int)cfg.stereo, (int)cfg.i2s_port);
  M5.Speaker.setBufferReleaseCallback(nullptr, on_release);
  run_phase("samples_1024", 1024, 30);
  run_phase("bytes_as_len_2048", 2048, 30);
  run_phase("samples_1024_again", 1024, 30);
  Serial.println("LENGTHPROBE_DONE");
  delay(200);
}

void loop() { delay(100); }
