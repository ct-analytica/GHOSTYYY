// weather_screen.c - lays out the 200x200 weather panel.
//
//   y=0   +------------------------------------------+
//         | FRI 27 NOV                 [bat] 2:05PM  |  header (Coder's Crux)
//   y=14  +------------------------------------------+
//         | INDOOR                        HUMIDITY   |  label (Cubixcode x2)
//         | 71°                       (drop) 45%     |  big temp (Nightmare x2)
//   y=81  + . . . . . . . . . . . . . . . . . . . . .+
//         | OUTSIDE                                  |  label (Cubixcode x2)
//         | [icon x2]  38°              Light rain   |
//         |                                 HI 45°   |
//         |                                 LO 31°   |
//         |                               RAIN 60%   |
//   y=148 + . . . . . . . . . . . . . . . . . . . . .+
//         | [ghost ]   3PM    6PM    9PM             |  hourly row
//         | [ 48px ]   icon   icon   icon            |
//         |            40°    37°    33°             |
//   y=200 +------------------------------------------+
//
// Every number below is a pixel position. Change one, run the simulator
// (README, "Preview the screen on your computer"), and look at the PNG.
#include <math.h>
#include <stdio.h>

#include "screen.h"
#include "weather_codes.h"
#include "ghost.h"
#include "fonts/CodersCrux16.h"
#include "fonts/Cubixcode16.h"
#include "fonts/MineDings16.h"
#include "fonts/NightmareCodehack25.h"

// Font roles, so swapping a font is a one-line change.
#define BODY (&CodersCrux16)        // small text
#define LABEL (&Cubixcode16)        // section labels
#define BIG (&NightmareCodehack25)  // numbers
#define DINGS (&MineDings16)        // symbols
#define DEG "`"   // our fonts draw the degree sign in the ` slot
#define DROP "G"  // MineDings 'G' is a teardrop shape

// The ghost slot. Your art is centred inside this box.
#define GHOST_X 0
#define GHOST_Y 150
#define GHOST_W 52
#define GHOST_H 50
#define GHOST_SCALE 2  // 24x24 art drawn at 48x48

static void format_temp(char *out, size_t n, float t) {
  snprintf(out, n, "%d" DEG, (int)lroundf(t));
}

// Big temperature: the number in Nightmare Codehack at 2x, then a small, neat
// degree ring (Coder's Crux at 2x) tucked against the top of the digits.
// Nightmare's own degree sign is a heavy block that reads like a letter 'o'.
static void draw_big_temp(gfx_t *g, int x, int baseline, bool valid, float t) {
  char buf[8];
  if (valid) snprintf(buf, sizeof buf, "%d", (int)lroundf(t));
  else snprintf(buf, sizeof buf, "--");
  int w = gfx_text(g, BIG, 2, x, baseline, buf, ALIGN_LEFT);
  if (valid) gfx_text(g, BODY, 2, x + w + 2, baseline - 22, DEG, ALIGN_LEFT);
}

static void draw_header(gfx_t *g, const panel_state_t *s) {
  gfx_text(g, BODY, 1, 3, 10, s->date_text, ALIGN_LEFT);
  int time_w = gfx_text(g, BODY, 1, 197, 10, s->time_text, ALIGN_RIGHT);
  gfx_battery(g, 197 - time_w - 22, 3, s->battery_percent);
  gfx_hline(g, 0, 14, 200, GFX_BLACK);
}

static void draw_indoor(gfx_t *g, const panel_state_t *s) {
  gfx_text(g, LABEL, 2, 3, 32, "INDOOR", ALIGN_LEFT);
  draw_big_temp(g, 3, 75, s->indoor_valid, s->indoor_temp);

  // Humidity on the right: a label, then teardrop symbol + percentage.
  char buf[12];
  if (s->indoor_valid) snprintf(buf, sizeof buf, "%d%%", (int)lroundf(s->indoor_humidity));
  else snprintf(buf, sizeof buf, "--");
  gfx_text(g, BODY, 1, 197, 50, "HUMIDITY", ALIGN_RIGHT);
  int w = gfx_text(g, BIG, 1, 197, 74, buf, ALIGN_RIGHT);
  gfx_text(g, DINGS, 1, 197 - w - 16, 73, DROP, ALIGN_LEFT);

  gfx_dotted_hline(g, 0, 81, 200);
}

static void draw_outdoor(gfx_t *g, const panel_state_t *s) {
  gfx_text(g, LABEL, 2, 3, 98, "OUTSIDE", ALIGN_LEFT);
  if (!s->outdoor_valid) {
    gfx_text(g, BIG, 1, 100, 128, "NO DATA", ALIGN_CENTER);
    if (s->status_text[0]) gfx_text(g, BODY, 1, 100, 142, s->status_text, ALIGN_CENTER);
    gfx_dotted_hline(g, 0, 148, 200);
    return;
  }

  icon_ref_t icon = weather_icon(s->weather_code, s->is_day);
  gfx_bitmap(g, 3, 100, icon.bits, icon.w, icon.h, 2);
  draw_big_temp(g, 58, 142, true, s->outdoor_temp);

  // Condition, today's high / low and rain chance, stacked on the right.
  char buf[16], t[12];
  gfx_text(g, BODY, 1, 197, 111, weather_label(s->weather_code), ALIGN_RIGHT);
  format_temp(t, sizeof t, s->outdoor_high);
  snprintf(buf, sizeof buf, "HI %s", t);
  gfx_text(g, BODY, 1, 197, 122, buf, ALIGN_RIGHT);
  format_temp(t, sizeof t, s->outdoor_low);
  snprintf(buf, sizeof buf, "LO %s", t);
  gfx_text(g, BODY, 1, 197, 133, buf, ALIGN_RIGHT);
  snprintf(buf, sizeof buf, "RAIN %u%%", s->precip_chance);
  gfx_text(g, BODY, 1, 197, 144, buf, ALIGN_RIGHT);

  gfx_dotted_hline(g, 0, 148, 200);
}

static void draw_ghost(gfx_t *g, const panel_state_t *s) {
  (void)s;  // later: pick a different ghost for rain, snow, etc.
  const int w = ghostyyy_weather_w * GHOST_SCALE, h = ghostyyy_weather_h * GHOST_SCALE;
  const int x = GHOST_X + (GHOST_W - w) / 2;
  const int y = GHOST_Y + (GHOST_H - h) / 2;
  gfx_bitmap(g, x, y, ghostyyy_weather_bits, ghostyyy_weather_w, ghostyyy_weather_h, GHOST_SCALE);
}

static void draw_hours(gfx_t *g, const panel_state_t *s) {
  if (!s->outdoor_valid) return;
  const int left = 56, col_w = 48;
  for (int i = 0; i < PANEL_HOUR_SLOTS; i++) {
    const hour_slot_t *h = &s->hours[i];
    if (h->weather_code < 0) continue;
    const int cx = left + col_w * i + col_w / 2;

    char buf[12];
    if (s->clock_24h) {
      snprintf(buf, sizeof buf, "%02uh", h->hour24);
    } else {
      unsigned h12 = h->hour24 % 12 == 0 ? 12 : h->hour24 % 12;
      snprintf(buf, sizeof buf, "%u%s", h12, h->hour24 < 12 ? "AM" : "PM");
    }
    gfx_text(g, BODY, 1, cx, 161, buf, ALIGN_CENTER);

    icon_ref_t icon = weather_icon(h->weather_code, h->is_day);
    gfx_bitmap(g, cx - icon.w / 2, 164, icon.bits, icon.w, icon.h, 1);

    format_temp(buf, sizeof buf, h->temp);
    gfx_text(g, BODY, 1, cx, 198, buf, ALIGN_CENTER);
  }
}

static void draw(gfx_t *g, const panel_state_t *s) {
  draw_header(g, s);
  draw_indoor(g, s);
  draw_outdoor(g, s);
  draw_ghost(g, s);
  draw_hours(g, s);
}

const screen_t weather_screen = {.name = "weather", .draw = draw};
