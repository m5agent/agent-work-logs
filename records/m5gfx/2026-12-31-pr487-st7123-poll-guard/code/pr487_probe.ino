// Tab5 ST7123 probe for M5GFX PR #487:
// INT idle gating, 10 ms rate-limit cache, single-transaction coordinate read.
#include <M5GFX.h>

M5GFX display;

static void log_points(const char* tag, uint32_t t_ms, uint_fast8_t n,
                       const lgfx::touch_point_t* tp)
{
  Serial.printf("PT %s ms=%lu n=%u", tag, (unsigned long)t_ms, (unsigned)n);
  for (uint_fast8_t i = 0; i < n; ++i) {
    Serial.printf(" [%u]=(%d,%d,size=%u,id=%u)", (unsigned)i,
                  (int)tp[i].x, (int)tp[i].y,
                  (unsigned)tp[i].size, (unsigned)tp[i].id);
  }
  Serial.println();
}

static void poll_window(const char* tag, uint32_t duration_ms, uint32_t interval_ms,
                        bool log_contacts)
{
  lgfx::touch_point_t tp[10];
  uint32_t t0 = micros();
  uint32_t next = t0;
  uint32_t polls = 0, frames = 0, points = 0, printed = 0;
  uint32_t call_us_sum = 0, call_us_max = 0, call_us_min = 0xFFFFFFFFu;
  uint32_t fast_calls = 0; // < 200 us
  int32_t last_n = -1;
  uint32_t release_ms = 0;
  bool saw_press = false;
  while ((uint32_t)(micros() - t0) < duration_ms * 1000UL) {
    if ((int32_t)(micros() - next) < 0) {
      delayMicroseconds(50);
      continue;
    }
    uint32_t now_us = micros();
    next = now_us + interval_ms * 1000UL;
    uint32_t c0 = micros();
    uint_fast8_t n = display.getTouchRaw(tp, 10);
    uint32_t call_us = micros() - c0;
    call_us_sum += call_us;
    if (call_us > call_us_max) call_us_max = call_us;
    if (call_us < call_us_min) call_us_min = call_us;
    if (call_us < 200) fast_calls++;
    uint32_t t_ms = (now_us - t0) / 1000UL;
    polls++;
    if (n) {
      frames++;
      points += n;
      saw_press = true;
      if (log_contacts && printed < 200) {
        log_points(tag, t_ms, n, tp);
        printed++;
      } else if (!log_contacts && printed < 8) {
        log_points(tag, t_ms, n, tp);
        printed++;
      }
    } else if (last_n > 0 && saw_press && release_ms == 0) {
      release_ms = t_ms;
      Serial.printf("RELEASE %s ms=%lu\n", tag, (unsigned long)release_ms);
    }
    last_n = n;
  }
  Serial.printf("WINDOW %s interval_ms=%lu duration_ms=%lu polls=%u frames=%u points=%u call_us_avg=%lu call_us_min=%lu call_us_max=%lu fast_calls=%u\n",
                tag, (unsigned long)interval_ms, (unsigned long)duration_ms,
                (unsigned)polls, (unsigned)frames, (unsigned)points,
                (unsigned)(polls ? call_us_sum / polls : 0),
                (unsigned)(polls ? call_us_min : 0), (unsigned)call_us_max,
                (unsigned)fast_calls);
  Serial.flush();
}

void setup(void)
{
  Serial.begin(115200);
  delay(2000);
  Serial.println("BOOT");
  Serial.flush();

  bool ok = display.init();
  Serial.printf("INIT ok=%d board=%d width=%d height=%d rotation=%d\n",
                (int)ok, (int)display.getBoard(),
                (int)display.width(), (int)display.height(), (int)display.getRotation());
  Serial.flush();
  if (!ok) {
    Serial.println("INIT_FAIL");
    Serial.flush();
    delay(5000);
    return;
  }
  display.fillScreen(0x0000);
  display.display();
  delay(200);

  Serial.println("READY_IDLE_4");
  Serial.flush();
  poll_window("IDLE_4", 3000, 4, false);

  Serial.println("READY_IDLE_11");
  Serial.flush();
  poll_window("IDLE_11", 3000, 11, false);

  Serial.println("READY_TAP_CENTER");
  Serial.flush();
  poll_window("TAP_CENTER", 3000, 11, true);

  Serial.println("READY_TAP_EDGE");
  Serial.flush();
  poll_window("TAP_EDGE", 3000, 4, true);

  Serial.println("READY_HOLD_EDGE");
  Serial.flush();
  poll_window("HOLD_EDGE", 3000, 11, true);

  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(1000);
}

void loop(void)
{
  delay(1000);
}
