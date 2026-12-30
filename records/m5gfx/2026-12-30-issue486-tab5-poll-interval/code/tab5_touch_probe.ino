// Tab5 ST7121/ST7123 polling-interval probe for M5GFX issue #486.
// Polls M5GFX getTouchRaw() at several intervals with no input, then logs
// host-injected tap/hold contacts from the virtual ST7123 model.
#include <M5GFX.h>

M5GFX display;

static bool s_display_ok = false;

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
  uint32_t first_poll_us = 0, last_poll_us = 0;
  uint32_t max_gap_us = 0;
  uint32_t total_elapsed_us = 0;
  uint32_t sum_gap_us = 0, gaps = 0;
  int32_t last_seen = -1;
  while ((uint32_t)(micros() - t0) < duration_ms * 1000UL) {
    if ((int32_t)(micros() - next) < 0) {
      delayMicroseconds(50);
      continue;
    }
    uint32_t now_us = micros();
    if (polls > 0) {
      uint32_t gap = now_us - last_poll_us;
      sum_gap_us += gap;
      gaps++;
      if (gap > max_gap_us) max_gap_us = gap;
    } else {
      first_poll_us = now_us;
    }
    last_poll_us = now_us;
    next = now_us + interval_ms * 1000UL;
    uint_fast8_t n = display.getTouchRaw(tp, 10);
    uint32_t t_ms = (now_us - t0) / 1000UL;
    polls++;
    if (n) {
      frames++;
      points += n;
      if (log_contacts && printed < 200) {
        log_points(tag, t_ms, n, tp);
        printed++;
      } else if (!log_contacts && printed < 8) {
        log_points(tag, t_ms, n, tp);
        printed++;
      }
      last_seen = n;
    } else {
      last_seen = 0;
    }
  }
  total_elapsed_us = micros() - t0;
  Serial.printf("WINDOW %s interval_ms=%lu duration_ms=%lu polls=%u frames=%u points=%u avg_gap_us=%lu max_gap_us=%lu elapsed_us=%lu\n",
                tag, (unsigned long)interval_ms, (unsigned long)duration_ms,
                (unsigned)polls, (unsigned)frames, (unsigned)points,
                (unsigned)(gaps ? sum_gap_us / gaps : 0), (unsigned)max_gap_us,
                (unsigned)total_elapsed_us);
  Serial.flush();
}

void setup(void)
{
  Serial.begin(115200);
  delay(2000);
  Serial.println("BOOT");
  Serial.flush();

  s_display_ok = display.init();
  Serial.printf("INIT ok=%d board=%d width=%d height=%d rotation=%d\n",
                (int)s_display_ok, (int)display.getBoard(),
                (int)display.width(), (int)display.height(), (int)display.getRotation());
  Serial.flush();
  if (!s_display_ok) {
    Serial.println("INIT_FAIL");
    Serial.flush();
    delay(5000);
    return;
  }
  display.fillScreen(0x0000);
  display.display();
  delay(200);

  static const uint32_t intervals[] = {4, 8, 11, 16, 20};
  char tag[32];
  for (size_t i = 0; i < sizeof(intervals) / sizeof(intervals[0]); ++i) {
    snprintf(tag, sizeof(tag), "IDLE_%lu", (unsigned long)intervals[i]);
    Serial.printf("READY_%s\n", tag);
    Serial.flush();
    poll_window(tag, 4000, intervals[i], false);
  }

  Serial.println("READY_TAP_CENTER");
  Serial.flush();
  poll_window("TAP_CENTER", 4000, 11, true);

  Serial.println("READY_TAP_EDGE");
  Serial.flush();
  poll_window("TAP_EDGE", 4000, 11, true);

  Serial.println("READY_HOLD_EDGE");
  Serial.flush();
  poll_window("HOLD_EDGE", 4000, 11, true);

  Serial.println("PROBE_DONE");
  Serial.flush();
  delay(1000);
}

void loop(void)
{
  delay(1000);
}
