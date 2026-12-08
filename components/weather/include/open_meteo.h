// open_meteo.h - fetches the forecast from Open-Meteo (free, no API key).
//
// API docs: https://open-meteo.com/en/docs
// Free for non-commercial use up to 10,000 calls a day. One call every
// 15 minutes is 96 a day.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "panel_state.h"

typedef struct {
  bool ok;
  char error[16];              // short message for the screen, e.g. "HTTP 500"
  int32_t utc_offset_seconds;  // your time zone, worked out by Open-Meteo
} forecast_result_t;

// Downloads the forecast and fills in the outdoor fields of `state`.
// WiFi must already be connected.
forecast_result_t open_meteo_fetch(float latitude, float longitude,
                                   bool fahrenheit, panel_state_t *state);

// The parsing half on its own, so it can be tested without a network.
forecast_result_t open_meteo_parse(const char *json, panel_state_t *state);
