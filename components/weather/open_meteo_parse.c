// open_meteo_parse.c - pulls the numbers we need out of Open-Meteo's JSON.
//
// No ESP-IDF code here, so tools/test_parse.sh can test it on a computer.
//
// The reply looks like this (trimmed):
//   { "utc_offset_seconds": -18000,
//     "current": { "time": "2026-11-27T14:15", "temperature_2m": 38.4,
//                  "weather_code": 61, "is_day": 1 },
//     "hourly":  { "time": ["2026-11-27T14:00", ...], "temperature_2m": [...],
//                  "weather_code": [...], "is_day": [...] },
//     "daily":   { "temperature_2m_max": [44.1, ...], "temperature_2m_min": [...],
//                  "precipitation_probability_max": [60, ...] } }
#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "open_meteo.h"

// Which hours ahead to show in the bottom row (0 = the current hour).
static const int HOUR_OFFSETS[PANEL_HOUR_SLOTS] = {3, 6, 9};

// Small helpers: read a number from an object or an array, with a fallback
// if it's missing. cJSON returns NULL for anything that isn't there.
static double num(const cJSON *obj, const char *key, double fallback) {
  const cJSON *item = cJSON_GetObjectItemCaseSensitive(obj, key);
  return cJSON_IsNumber(item) ? item->valuedouble : fallback;
}

static double num_at(const cJSON *obj, const char *key, int index, double fallback) {
  const cJSON *arr = cJSON_GetObjectItemCaseSensitive(obj, key);
  const cJSON *item = cJSON_GetArrayItem(arr, index);
  return cJSON_IsNumber(item) ? item->valuedouble : fallback;
}

forecast_result_t open_meteo_parse(const char *json, panel_state_t *state) {
  forecast_result_t r = {0};
  cJSON *root = cJSON_Parse(json);
  if (!root) {
    snprintf(r.error, sizeof r.error, "BAD JSON");
    return r;
  }

  const cJSON *current = cJSON_GetObjectItemCaseSensitive(root, "current");
  const cJSON *hourly = cJSON_GetObjectItemCaseSensitive(root, "hourly");
  const cJSON *daily = cJSON_GetObjectItemCaseSensitive(root, "daily");
  if (!cJSON_IsObject(current)) {
    snprintf(r.error, sizeof r.error, "NO CURRENT");
    cJSON_Delete(root);
    return r;
  }

  r.utc_offset_seconds = (int32_t)num(root, "utc_offset_seconds", 0);

  state->outdoor_temp = num(current, "temperature_2m", 0);
  state->weather_code = (int16_t)num(current, "weather_code", -1);
  state->is_day = num(current, "is_day", 1) == 1;

  // "daily" values are arrays with one entry per day; [0] is today.
  state->outdoor_high = num_at(daily, "temperature_2m_max", 0, 0);
  state->outdoor_low = num_at(daily, "temperature_2m_min", 0, 0);
  state->precip_chance = (uint8_t)num_at(daily, "precipitation_probability_max", 0, 0);

  // "hourly" arrays start at the current hour.
  const cJSON *times = cJSON_GetObjectItemCaseSensitive(hourly, "time");
  for (int i = 0; i < PANEL_HOUR_SLOTS; i++) {
    int idx = HOUR_OFFSETS[i];
    hour_slot_t *slot = &state->hours[i];
    const cJSON *t = cJSON_GetArrayItem(times, idx);  // "2026-11-27T17:00"
    if (!cJSON_IsString(t) || strlen(t->valuestring) < 13) {
      slot->weather_code = -1;  // not enough data; the screen skips this slot
      continue;
    }
    slot->hour24 = (t->valuestring[11] - '0') * 10 + (t->valuestring[12] - '0');
    slot->temp = num_at(hourly, "temperature_2m", idx, 0);
    slot->weather_code = (int16_t)num_at(hourly, "weather_code", idx, -1);
    slot->is_day = num_at(hourly, "is_day", idx, 1) == 1;
  }

  cJSON_Delete(root);
  state->outdoor_valid = true;
  r.ok = true;
  return r;
}
