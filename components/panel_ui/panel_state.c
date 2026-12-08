#include "panel_state.h"

#include <string.h>

void panel_state_init(panel_state_t *s) {
  memset(s, 0, sizeof *s);  // all numbers 0, all strings empty, all flags false
  s->battery_percent = -1;
  s->weather_code = -1;
  s->is_day = true;
  for (int i = 0; i < PANEL_HOUR_SLOTS; i++) s->hours[i].weather_code = -1;
}
