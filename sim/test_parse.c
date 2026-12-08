// test_parse.c - checks open_meteo_parse() against a saved Open-Meteo reply.
// Run with: bash tools/test_parse.sh
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "open_meteo.h"

static int failures = 0;
#define CHECK(cond)                                              \
  do {                                                           \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", #cond, __LINE__); failures++; } \
  } while (0)

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "sim/sample_open_meteo.json";
  FILE *f = fopen(path, "rb");
  if (!f) { perror(path); return 1; }
  static char json[16384];
  size_t n = fread(json, 1, sizeof json - 1, f);
  json[n] = '\0';
  fclose(f);

  panel_state_t s;
  panel_state_init(&s);
  forecast_result_t r = open_meteo_parse(json, &s);

  CHECK(r.ok);
  CHECK(r.utc_offset_seconds == -18000);
  CHECK(s.outdoor_valid);
  CHECK(s.weather_code == 61);
  CHECK(s.outdoor_temp > 38.3f && s.outdoor_temp < 38.5f);
  CHECK(s.outdoor_high > 44.0f && s.outdoor_high < 44.2f);
  CHECK(s.precip_chance == 60);
  CHECK(s.hours[0].hour24 == 17);
  CHECK(s.hours[1].hour24 == 20);
  CHECK(s.hours[2].hour24 == 23);
  CHECK(s.hours[2].weather_code == 71);
  CHECK(!s.hours[2].is_day);

  // Garbage in -> a clean error, not a crash.
  panel_state_t bad;
  panel_state_init(&bad);
  forecast_result_t rb = open_meteo_parse("{not json", &bad);
  CHECK(!rb.ok && strcmp(rb.error, "BAD JSON") == 0);
  CHECK(!bad.outdoor_valid);

  printf(failures ? "%d check(s) failed\n" : "all checks passed\n", failures);
  return failures ? 1 : 0;
}
