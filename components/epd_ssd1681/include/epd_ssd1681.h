// epd_ssd1681.h - driver for the 1.54" 200x200 black/white e-paper (SSD1681).
//
// The panel has its own memory holding one picture. We send it a whole
// 5000-byte framebuffer (from gfx.h) over SPI, then tell it to "refresh",
// which physically moves the black and white particles. That takes ~2 s and
// flashes the screen, which also clears any leftover ghost image.
//
// The command sequence and waveform table come from Waveshare's own demo
// driver for this board (epaper_driver_bsp.cpp in their V2 examples).
#pragma once
#include <stdint.h>
#include "esp_err.h"

typedef struct {
  int pin_sck, pin_mosi, pin_cs, pin_dc, pin_rst, pin_busy;
} epd_pins_t;

// Sets up SPI and the GPIOs, resets the panel and loads its settings.
// The panel's power rail must already be on.
esp_err_t epd_init(const epd_pins_t *pins);

// Sends a full 200x200 framebuffer (5000 bytes, 1 = white) and refreshes.
// Blocks until the panel says it's done.
esp_err_t epd_show(const uint8_t *framebuffer);

// Puts the controller into deep sleep. The picture stays on screen.
void epd_sleep(void);
