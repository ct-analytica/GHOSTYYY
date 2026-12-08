// panel_state.h - everything a screen needs to know, in one plain struct.
//
// Screens never touch WiFi, sensors or the internet. main.c fills in a
// panel_state_t and hands it to a screen to draw. That split is what lets the
// desktop simulator (sim/) draw the exact same screen with fake data, and it's
// what lets a future voice assistant reuse this panel as its idle screen.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PANEL_HOUR_SLOTS 3

// One slot of the small "next few hours" forecast row.
typedef struct {
  uint8_t hour24;        // 0..23, local time
  int16_t weather_code;  // WMO code from Open-Meteo, -1 = no data
  bool is_day;
  float temp;
} hour_slot_t;

typedef struct {
  // --- Header ---
  char date_text[16];     // e.g. "FRI 27 NOV"
  char time_text[12];     // e.g. "2:05PM" (time of this refresh)
  int8_t battery_percent; // -1 = unknown / USB only
  bool clock_24h;         // "15h" instead of "3PM" in the hourly row

  // --- Indoor (onboard SHTC3 sensor) ---
  bool indoor_valid;
  float indoor_temp;
  float indoor_humidity;

  // --- Outdoor (Open-Meteo) ---
  bool outdoor_valid;
  float outdoor_temp;
  float outdoor_high;
  float outdoor_low;
  uint8_t precip_chance;  // today's max, percent
  int16_t weather_code;
  bool is_day;
  hour_slot_t hours[PANEL_HOUR_SLOTS];

  // Short status shown when something went wrong ("WIFI FAILED", "HTTP 500").
  char status_text[16];
} panel_state_t;

// Sets every field to "no data yet".
void panel_state_init(panel_state_t *s);
