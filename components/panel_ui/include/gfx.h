// gfx.h - a tiny 1-bit graphics library for the 200x200 e-paper.
//
// Everything is drawn into a framebuffer in RAM (5000 bytes: 200x200 pixels,
// 1 bit each). When the picture is done, the e-paper driver sends the whole
// buffer to the panel in one go.
//
// The buffer uses the panel's own memory layout, so the driver can send it
// without converting: 25 bytes per row, leftmost pixel in the highest bit,
// and a 1 bit means WHITE (that's how the SSD1681 controller wants it).
//
// This file has no ESP-IDF code in it, which is why the desktop simulator
// (sim/) can use it unchanged.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "gfxfont.h"

#define GFX_WIDTH 200
#define GFX_HEIGHT 200
#define GFX_BUF_SIZE (GFX_WIDTH * GFX_HEIGHT / 8)

typedef enum { GFX_WHITE = 0, GFX_BLACK = 1 } gfx_color_t;
typedef enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT } gfx_align_t;

typedef struct {
  uint8_t buf[GFX_BUF_SIZE];
  uint8_t rotation;  // 0..3, quarter turns clockwise
} gfx_t;

void gfx_init(gfx_t *g, uint8_t rotation);
void gfx_fill(gfx_t *g, gfx_color_t color);

// Basic shapes. Anything outside the screen is silently clipped.
void gfx_pixel(gfx_t *g, int x, int y, gfx_color_t color);
void gfx_hline(gfx_t *g, int x, int y, int w, gfx_color_t color);
void gfx_fill_rect(gfx_t *g, int x, int y, int w, int h, gfx_color_t color);
void gfx_rect(gfx_t *g, int x, int y, int w, int h, gfx_color_t color);
void gfx_dotted_hline(gfx_t *g, int x, int y, int w);

// Draws 1-bit art (from tools/img2bitmap.py) in black, each source pixel
// becoming a scale x scale block. White source pixels are left untouched.
void gfx_bitmap(gfx_t *g, int x, int y, const uint8_t *bits, int w, int h,
                int scale);

// Draws text so its *baseline* sits at y. Letters sit on the baseline; parts
// like the tail of 'g' hang below it. x is the left edge, the centre, or the
// right edge, depending on align. scale 2 doubles every pixel.
// Returns the text's width in pixels.
int gfx_text(gfx_t *g, const GFXfont *font, int scale, int x, int baseline_y,
             const char *text, gfx_align_t align);

// Width the text would take, without drawing it.
int gfx_text_width(const GFXfont *font, int scale, const char *text);

// A small battery outline with a fill bar. percent < 0 draws nothing.
void gfx_battery(gfx_t *g, int x, int y, int percent);
