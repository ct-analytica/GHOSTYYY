// main.c - the desk weather panel's "wake, update, sleep" cycle.
//
// The board spends almost all its time in deep sleep (a few microamps).
// Every REFRESH_MINUTES it wakes up and runs app_main() from the top:
//
//   1. power up the board and read the indoor sensor
//   2. join WiFi, download the forecast, set the clock
//   3. draw the screen and send it to the e-paper
//   4. go back to deep sleep
//
// Deep sleep restarts the chip, so every wake is a fresh boot. Values that
// must survive sleep live in RTC memory, marked RTC_DATA_ATTR.
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#include "esp_attr.h"
#include "esp_log.h"

#include "board.h"
#include "epd_ssd1681.h"
#include "gfx.h"
#include "net.h"
#include "open_meteo.h"
#include "screen.h"
#include "shtc3.h"

#if __has_include("config.h")
#include "config.h"
#else
#error "main/config.h is missing. Copy main/config.example.h to main/config.h and fill it in."
#endif

static const char *TAG = "panel";

// ---------- memory that survives deep sleep ----------
// We keep the last good forecast here and show it if WiFi fails next time.
RTC_DATA_ATTR static panel_state_t s_last;
RTC_DATA_ATTR static bool s_have_last;
RTC_DATA_ATTR static int32_t s_utc_offset;  // re-applied on every boot
RTC_DATA_ATTR static uint32_t s_boot_count;

// The framebuffer: 5000 bytes. Static so it isn't on the (small) task stack.
static gfx_t s_gfx;

static float c_to_f(float c) { return c * 9.0f / 5.0f + 32.0f; }

static void fill_date_time(panel_state_t *s) {
  if (!net_clock_is_set()) return;
  time_t now = time(NULL);
  struct tm t;
  localtime_r(&now, &t);
  strftime(s->date_text, sizeof s->date_text, "%a %d %b", &t);
  for (char *p = s->date_text; *p; p++) *p = toupper((unsigned char)*p);  // "FRI 27 NOV"
  if (s->clock_24h) {
    strftime(s->time_text, sizeof s->time_text, "%H:%M", &t);
  } else {
    int h12 = t.tm_hour % 12 == 0 ? 12 : t.tm_hour % 12;
    snprintf(s->time_text, sizeof s->time_text, "%d:%02d%s", h12, t.tm_min,
             t.tm_hour < 12 ? "AM" : "PM");
  }
}

// Sleep until just after the next quarter hour (or whatever REFRESH_MINUTES
// is), so updates land at tidy times like 2:00, 2:15, 2:30.
static uint32_t seconds_until_next_refresh(void) {
  const uint32_t period = REFRESH_MINUTES * 60;
  if (!net_clock_is_set()) return period;
  // Line up with local time, so "every 15 minutes" means :00 :15 :30 :45.
  time_t local = time(NULL) + s_utc_offset;
  uint32_t wait = period - (uint32_t)(local % period) + 20;  // +20 s: let Open-Meteo update
  if (wait < 60) wait += period;
  return wait;
}

// Copies the outdoor half of the last good forecast into s.
static void use_last_forecast(panel_state_t *s) {
  s->outdoor_valid = true;
  s->outdoor_temp = s_last.outdoor_temp;
  s->outdoor_high = s_last.outdoor_high;
  s->outdoor_low = s_last.outdoor_low;
  s->precip_chance = s_last.precip_chance;
  s->weather_code = s_last.weather_code;
  s->is_day = s_last.is_day;
  memcpy(s->hours, s_last.hours, sizeof s->hours);
}

void app_main(void) {
  board_init();
  s_boot_count++;
  ESP_LOGI(TAG, "wake #%lu%s", (unsigned long)s_boot_count,
           board_woke_by_button() ? " (button)" : "");
  if (s_utc_offset != 0) net_set_utc_offset(s_utc_offset);

  panel_state_t state;
  panel_state_init(&state);
  state.clock_24h = USE_24H_CLOCK;
  state.battery_percent = board_battery_percent();

  // ---- 1. indoor sensor ----
  float t_c, rh;
  esp_err_t err = shtc3_init(board_i2c_bus());
  if (err == ESP_OK) err = shtc3_read(&t_c, &rh);
  if (err == ESP_OK) {
    state.indoor_valid = true;
    state.indoor_temp = (USE_FAHRENHEIT ? c_to_f(t_c) : t_c) + INDOOR_TEMP_OFFSET;
    state.indoor_humidity = rh;
    ESP_LOGI(TAG, "indoor %.1f C, %.0f %%RH", t_c, rh);
  } else {
    ESP_LOGW(TAG, "SHTC3 did not answer: %s", esp_err_to_name(err));
    // Who IS on the bus? 0x70 = SHTC3, 0x51 = RTC, 0x18 = audio codec.
    const uint8_t addrs[] = {0x70, 0x51, 0x18};
    for (int i = 0; i < 3; i++) {
      esp_err_t p = i2c_master_probe(board_i2c_bus(), addrs[i], 100);
      ESP_LOGW(TAG, "  i2c 0x%02x: %s", addrs[i], p == ESP_OK ? "answers" : esp_err_to_name(p));
    }
  }

  // ---- 2. forecast ----
  if (net_wifi_connect(WIFI_SSID, WIFI_PASSWORD, 15000)) {
    forecast_result_t r = open_meteo_fetch(LATITUDE, LONGITUDE, USE_FAHRENHEIT, &state);
    if (r.ok) {
      s_utc_offset = r.utc_offset_seconds;
      net_set_utc_offset(s_utc_offset);
      if (!net_sync_clock(5000)) ESP_LOGW(TAG, "time server did not answer");
    } else {
      ESP_LOGW(TAG, "forecast failed: %s", r.error);
      snprintf(state.status_text, sizeof state.status_text, "%s", r.error);
    }
  } else {
    ESP_LOGW(TAG, "WiFi failed");
    snprintf(state.status_text, sizeof state.status_text, "WIFI FAILED");
  }
  net_wifi_stop();

  // Fresh forecast? Remember it. Otherwise reuse the last good one.
  if (state.outdoor_valid) {
    s_last = state;
    s_have_last = true;
  } else if (s_have_last) {
    use_last_forecast(&state);
  }

  fill_date_time(&state);
  if (state.status_text[0] && state.outdoor_valid) {
    // Showing old data: say so where the time normally goes.
    snprintf(state.time_text, sizeof state.time_text, "OLD");
  }

  // ---- 3. draw ----
  const screen_t *screen = &weather_screen;  // later: pick by mode
  gfx_init(&s_gfx, DISPLAY_ROTATION);
  screen->draw(&s_gfx, &state);

  epd_pins_t pins = {
      .pin_sck = PIN_EPD_SCK, .pin_mosi = PIN_EPD_MOSI, .pin_cs = PIN_EPD_CS,
      .pin_dc = PIN_EPD_DC, .pin_rst = PIN_EPD_RST, .pin_busy = PIN_EPD_BUSY};
  if (epd_init(&pins) == ESP_OK) {
    epd_show(s_gfx.buf);
    epd_sleep();
  } else {
    ESP_LOGE(TAG, "e-paper did not respond");
  }

  // ---- 4. sleep ----
  board_deep_sleep(seconds_until_next_refresh());
}
