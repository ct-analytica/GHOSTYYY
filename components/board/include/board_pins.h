// board_pins.h - GPIO map for the Waveshare ESP32-S3-ePaper-1.54 (V2).
//
// Checked against Waveshare's own demo code (user_config.h and
// board_power_bsp.cpp in github.com/waveshareteam/ESP32-S3-ePaper-1.54).
// V1 and V2 boards use the same pins; V2 has 8 MB octal PSRAM.
#pragma once

// --- E-paper panel (SSD1681 controller, 200x200, SPI) ---
#define PIN_EPD_BUSY 8
#define PIN_EPD_RST 9
#define PIN_EPD_DC 10
#define PIN_EPD_CS 11
#define PIN_EPD_SCK 12
#define PIN_EPD_MOSI 13
#define PIN_EPD_PWR 6  // ACTIVE-LOW: write LOW to power the panel

// --- I2C bus: SHTC3 temp/humidity sensor (0x70) and PCF85063 RTC (0x51) ---
#define PIN_I2C_SDA 47
#define PIN_I2C_SCL 48
#define PIN_RTC_INT 5  // PCF85063 alarm output (not used yet)

// --- Power ---
// The board has a "power latch": when running on battery, the ESP32 must
// hold this pin HIGH or the board switches itself off.
#define PIN_VBAT_LATCH 17
// ACTIVE-LOW power for the ES8311 mic/speaker codec. The codec shares the
// I2C bus, so it must be ON whenever I2C is used (see board_init()).
#define PIN_AUDIO_PWR 42
#define PIN_BATT_ADC 4    // battery voltage through a 1:2 divider

// --- Buttons (both read LOW when pressed) ---
#define PIN_BTN_BOOT 0
#define PIN_BTN_PWR 18
