// gfxfont.h - the bitmap font format used by the panel.
//
// It's the same layout Adafruit GFX uses, so fonts made by Adafruit's
// `fontconvert` work here too. Our own converter is tools/ttf2gfx.py.
//
// How it works: every character is a small 1-bit picture. All the pictures
// are packed back to back into one byte array (`bitmap`). For each character
// a GFXglyph says where its picture starts, how big it is, and where to put it
// relative to the cursor.
#pragma once
#include <stdint.h>

typedef struct {
  uint16_t bitmapOffset;  // where this glyph's bits start in GFXfont.bitmap
  uint8_t width;          // picture size in pixels
  uint8_t height;
  uint8_t xAdvance;       // how far to move the cursor right afterwards
  int8_t xOffset;         // picture's top-left corner, relative to the cursor
  int8_t yOffset;         // (negative y = above the baseline)
} GFXglyph;

typedef struct {
  const uint8_t *bitmap;   // all glyph pictures, packed 1 bit per pixel
  const GFXglyph *glyph;   // one entry per character, first..last
  uint16_t first;          // first character code in the font (usually ' ')
  uint16_t last;           // last character code (usually '~')
  uint8_t yAdvance;        // line height
} GFXfont;
