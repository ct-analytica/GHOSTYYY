// board.h - power, battery, I2C and sleep for the Waveshare ESP32-S3-ePaper-1.54.
//
// Everything specific to *this* board's wiring lives in this component, so
// the rest of the code never has to know about power latches or pin numbers.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"
#include "board_pins.h"

// Call first thing in app_main(). Latches battery power on, powers the
// e-paper, keeps the audio codec off, and starts the I2C bus.
void board_init(void);

// The I2C bus that board_init() created (the SHTC3 sensor and RTC are on it).
i2c_master_bus_handle_t board_i2c_bus(void);

// Battery voltage in volts, and a rough 0..100 charge estimate.
// The percentage is -1 when there seems to be no battery (USB only).
float board_battery_volts(void);
int board_battery_percent(void);

// True if this boot happened because BOOT was pressed during deep sleep.
bool board_woke_by_button(void);

// Turns the panel off and deep-sleeps for `seconds`. A press of the BOOT
// button wakes the board early. Never returns: waking restarts app_main().
void board_deep_sleep(uint32_t seconds) __attribute__((noreturn));
