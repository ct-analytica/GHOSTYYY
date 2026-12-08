// weather_codes.h - turns Open-Meteo's numeric weather codes into words and icons.
//
// Open-Meteo uses the WMO "weather interpretation codes":
//   0 clear, 1-3 mostly clear to overcast, 45/48 fog, 51-57 drizzle,
//   61-67 rain, 71-77 snow, 80-82 showers, 85-86 snow showers, 95-99 storms.
// Full table: https://open-meteo.com/en/docs (search "WMO Weather interpretation codes").
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
  const uint8_t *bits;
  uint16_t w, h;
} icon_ref_t;

// Short label, at most 11 characters so it fits the right-hand column.
const char *weather_label(int code);

// 24x24 icon for a code. is_day picks sun vs moon for clear skies.
icon_ref_t weather_icon(int code, bool is_day);
