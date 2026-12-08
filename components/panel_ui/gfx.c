#include "gfx.h"

#include <string.h>

void gfx_init(gfx_t *g, uint8_t rotation) {
  g->rotation = rotation & 3;
  gfx_fill(g, GFX_WHITE);
}

void gfx_fill(gfx_t *g, gfx_color_t color) {
  // 1 bits are white, so white is all 0xFF and black is all 0x00.
  memset(g->buf, color == GFX_WHITE ? 0xFF : 0x00, sizeof g->buf);
}

void gfx_pixel(gfx_t *g, int x, int y, gfx_color_t color) {
  // Turn the "logical" (rotated) position into a position in the buffer.
  int t;
  switch (g->rotation) {
    case 1: t = x; x = GFX_WIDTH - 1 - y; y = t; break;
    case 2: x = GFX_WIDTH - 1 - x; y = GFX_HEIGHT - 1 - y; break;
    case 3: t = x; x = y; y = GFX_HEIGHT - 1 - t; break;
    default: break;
  }
  if (x < 0 || y < 0 || x >= GFX_WIDTH || y >= GFX_HEIGHT) return;

  int index = y * (GFX_WIDTH / 8) + x / 8;  // which byte
  uint8_t mask = 0x80 >> (x & 7);            // which bit in that byte
  if (color == GFX_BLACK) g->buf[index] &= ~mask;  // clear bit = black
  else g->buf[index] |= mask;                       // set bit = white
}

void gfx_hline(gfx_t *g, int x, int y, int w, gfx_color_t color) {
  for (int i = 0; i < w; i++) gfx_pixel(g, x + i, y, color);
}

void gfx_fill_rect(gfx_t *g, int x, int y, int w, int h, gfx_color_t color) {
  for (int j = 0; j < h; j++) gfx_hline(g, x, y + j, w, color);
}

void gfx_rect(gfx_t *g, int x, int y, int w, int h, gfx_color_t color) {
  gfx_hline(g, x, y, w, color);
  gfx_hline(g, x, y + h - 1, w, color);
  for (int j = 1; j < h - 1; j++) {
    gfx_pixel(g, x, y + j, color);
    gfx_pixel(g, x + w - 1, y + j, color);
  }
}

void gfx_dotted_hline(gfx_t *g, int x, int y, int w) {
  for (int i = 0; i < w; i += 2) gfx_pixel(g, x + i, y, GFX_BLACK);
}

void gfx_bitmap(gfx_t *g, int x, int y, const uint8_t *bits, int w, int h,
                int scale) {
  if (scale < 1) scale = 1;
  const int stride = (w + 7) / 8;  // bytes per row of the source art
  for (int row = 0; row < h; row++) {
    for (int col = 0; col < w; col++) {
      if (bits[row * stride + col / 8] & (0x80 >> (col & 7))) {
        gfx_fill_rect(g, x + col * scale, y + row * scale, scale, scale,
                      GFX_BLACK);
      }
    }
  }
}

static const GFXglyph *find_glyph(const GFXfont *font, char ch) {
  uint8_t c = (uint8_t)ch;
  if (c < font->first || c > font->last) return NULL;
  return &font->glyph[c - font->first];
}

int gfx_text_width(const GFXfont *font, int scale, const char *text) {
  int w = 0;
  for (const char *p = text; *p; p++) {
    const GFXglyph *gl = find_glyph(font, *p);
    if (gl) w += gl->xAdvance * scale;
  }
  return w;
}

// Draws one character with its cursor at (x, baseline). Glyph bits are one
// continuous stream (no padding at row ends), so we walk it bit by bit.
static void draw_glyph(gfx_t *g, const GFXfont *font, const GFXglyph *gl,
                       int scale, int x, int baseline) {
  const uint8_t *bits = font->bitmap + gl->bitmapOffset;
  int bit_index = 0;
  for (int row = 0; row < gl->height; row++) {
    for (int col = 0; col < gl->width; col++, bit_index++) {
      if (bits[bit_index / 8] & (0x80 >> (bit_index & 7))) {
        int px = x + (gl->xOffset + col) * scale;
        int py = baseline + (gl->yOffset + row) * scale;
        gfx_fill_rect(g, px, py, scale, scale, GFX_BLACK);
      }
    }
  }
}

int gfx_text(gfx_t *g, const GFXfont *font, int scale, int x, int baseline_y,
             const char *text, gfx_align_t align) {
  int w = gfx_text_width(font, scale, text);
  if (align == ALIGN_CENTER) x -= w / 2;
  if (align == ALIGN_RIGHT) x -= w;
  for (const char *p = text; *p; p++) {
    const GFXglyph *gl = find_glyph(font, *p);
    if (!gl) continue;
    draw_glyph(g, font, gl, scale, x, baseline_y);
    x += gl->xAdvance * scale;
  }
  return w;
}

void gfx_battery(gfx_t *g, int x, int y, int percent) {
  if (percent < 0) return;
  if (percent > 100) percent = 100;
  const int w = 14, h = 7;
  gfx_rect(g, x, y, w, h, GFX_BLACK);
  gfx_fill_rect(g, x + w, y + 2, 2, 3, GFX_BLACK);  // the little + nub
  int fill = (percent * (w - 4) + 50) / 100;
  if (fill > 0) gfx_fill_rect(g, x + 2, y + 2, fill, h - 4, GFX_BLACK);
}
