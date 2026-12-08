#include "weather_codes.h"
#include "icons.h"

// ICON(sun) expands to {icon_sun_bits, icon_sun_w, icon_sun_h}.
#define ICON(name) ((icon_ref_t){icon_##name##_bits, icon_##name##_w, icon_##name##_h})

const char *weather_label(int code) {
  switch (code) {
    case 0: return "Clear";
    case 1: return "Few clouds";
    case 2: return "Some clouds";
    case 3: return "Overcast";
    case 45: case 48: return "Fog";
    case 51: case 53: case 55: return "Drizzle";
    case 56: case 57: return "Icy drizzle";
    case 61: return "Light rain";
    case 63: return "Rain";
    case 65: return "Heavy rain";
    case 66: case 67: return "Icy rain";
    case 71: return "Light snow";
    case 73: return "Snow";
    case 75: return "Heavy snow";
    case 77: return "Snow grains";
    case 80: case 81: return "Showers";
    case 82: return "Downpour";
    case 85: case 86: return "Snow shower";
    case 95: return "Thunder";
    case 96: case 99: return "Hail storm";
    default: return "--";
  }
}

icon_ref_t weather_icon(int code, bool is_day) {
  if (code == 0 || code == 1) return is_day ? ICON(sun) : ICON(moon);
  if (code == 2) return ICON(partly);
  if (code == 3) return ICON(cloud);
  if (code == 45 || code == 48) return ICON(fog);
  if (code >= 51 && code <= 57) return ICON(drizzle);
  if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) return ICON(rain);
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return ICON(snow);
  if (code >= 95) return ICON(storm);
  return ICON(cloud);
}
