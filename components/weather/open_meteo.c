// open_meteo.c - downloads the forecast over HTTP.
#include "open_meteo.h"

#include <stdio.h>
#include <stdlib.h>

#include "esp_http_client.h"
#include "esp_log.h"

static const char *TAG = "open_meteo";

// The reply is about 2 KB; leave plenty of room.
#define MAX_REPLY 8192

forecast_result_t open_meteo_fetch(float latitude, float longitude,
                                   bool fahrenheit, panel_state_t *state) {
  forecast_result_t r = {0};

  // Each "current=", "hourly=" and "daily=" list names the values we want.
  // timezone=auto makes all times local to the location, so you never have
  // to configure a time zone yourself.
  // Plain http:// keeps this simple: it's public weather data and we send
  // nothing secret. (For https, add the certificate bundle; see the docs
  // for esp_crt_bundle.)
  char url[512];
  snprintf(url, sizeof url,
           "http://api.open-meteo.com/v1/forecast"
           "?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,weather_code,is_day"
           "&hourly=temperature_2m,weather_code,is_day"
           "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&forecast_days=2&forecast_hours=12%s",
           latitude, longitude, fahrenheit ? "&temperature_unit=fahrenheit" : "");
  ESP_LOGI(TAG, "GET %s", url);

  esp_http_client_config_t cfg = {.url = url, .timeout_ms = 10000};
  esp_http_client_handle_t client = esp_http_client_init(&cfg);
  char *body = malloc(MAX_REPLY);
  if (!client || !body) {
    snprintf(r.error, sizeof r.error, "NO MEMORY");
    goto done;
  }

  // open -> read headers -> read the body in a loop -> close.
  if (esp_http_client_open(client, 0) != ESP_OK) {
    snprintf(r.error, sizeof r.error, "NO SERVER");
    goto done;
  }
  esp_http_client_fetch_headers(client);
  int status = esp_http_client_get_status_code(client);
  if (status != 200) {
    snprintf(r.error, sizeof r.error, "HTTP %d", status);
    goto done;
  }
  int len = 0;
  while (len < MAX_REPLY - 1) {
    int n = esp_http_client_read(client, body + len, MAX_REPLY - 1 - len);
    if (n <= 0) break;  // 0 = finished, negative = error
    len += n;
  }
  body[len] = '\0';
  ESP_LOGI(TAG, "got %d bytes", len);

  r = open_meteo_parse(body, state);

done:
  // C has no automatic cleanup, so every exit goes through here. "goto done"
  // is the usual C idiom for this.
  if (client) esp_http_client_cleanup(client);
  free(body);
  return r;
}
