// screen.h - what every full-screen view looks like.
//
// C has no classes, so a "screen" is a struct holding a function pointer.
// Each screen file defines one of these, and main.c just calls
// `screen->draw(...)` without caring which screen it is. That's the same idea
// as an interface in other languages (or a trait in Rust).
//
// Today there's only weather_screen. A voice assistant could later add a
// listening_screen and an answer_screen, and use this one as the idle screen.
#pragma once
#include "gfx.h"
#include "panel_state.h"

typedef struct {
  const char *name;
  // Draw the whole frame. The caller has already cleared g to white and will
  // send it to the e-paper afterwards. Screens only draw: no WiFi, no sleep.
  void (*draw)(gfx_t *g, const panel_state_t *s);
} screen_t;

extern const screen_t weather_screen;
