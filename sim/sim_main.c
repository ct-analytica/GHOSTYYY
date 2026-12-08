// sim_main.c - draws the panel on your computer instead of the e-paper.
//
// It runs the same weather_screen the board uses, with made-up weather, and
// saves the 200x200 framebuffer as a .pbm image. tools/sim.sh compiles this
// and turns the .pbm into a PNG you can open.
//
// Edit the fake data below (or the layout in components/panel_ui/
// weather_screen.c) and re-run the script. Much faster than flashing.
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "screen.h"

static void fake_weather(panel_state_t *s) {
  panel_state_init(s);
  strcpy(s->date_text, "FRI 27 NOV");
  strcpy(s->time_text, "2:05PM");
  s->battery_percent = 72;

  s->indoor_valid = true;
  s->indoor_temp = 70.6f;
  s->indoor_humidity = 41.2f;

  s->outdoor_valid = true;
  s->outdoor_temp = 38.4f;
  s->outdoor_high = 44;
  s->outdoor_low = 31;
  s->precip_chance = 60;
  s->weather_code = 61;  // light rain
  s->is_day = true;

  s->hours[0] = (hour_slot_t){15, 61, true, 39};
  s->hours[1] = (hour_slot_t){18, 3, false, 36};
  s->hours[2] = (hour_slot_t){21, 71, false, 33};
}

// PBM is the simplest image format there is: a header, then 1 = black.
static int save_pbm(const gfx_t *g, const char *path) {
  FILE *f = fopen(path, "w");
  if (!f) return -1;
  fprintf(f, "P1\n%d %d\n", GFX_WIDTH, GFX_HEIGHT);
  for (int y = 0; y < GFX_HEIGHT; y++) {
    for (int x = 0; x < GFX_WIDTH; x++) {
      int white = g->buf[y * (GFX_WIDTH / 8) + x / 8] & (0x80 >> (x & 7));
      fputc(white ? '0' : '1', f);
    }
    fputc('\n', f);
  }
  fclose(f);
  return 0;
}

int main(int argc, char **argv) {
  const char *out = argc > 1 ? argv[1] : "screen.pbm";
  const char *scenario = argc > 2 ? argv[2] : "normal";

  panel_state_t state;
  fake_weather(&state);
  if (strcmp(scenario, "offline") == 0) {  // what you see when WiFi fails
    state.outdoor_valid = false;
    strcpy(state.status_text, "WIFI FAILED");
  }

  static gfx_t g;  // static: 5 KB is a bit big for the stack on some systems
  gfx_init(&g, 0);
  weather_screen.draw(&g, &state);
  if (save_pbm(&g, out) != 0) {
    fprintf(stderr, "could not write %s\n", out);
    return 1;
  }
  printf("wrote %s\n", out);
  return 0;
}
