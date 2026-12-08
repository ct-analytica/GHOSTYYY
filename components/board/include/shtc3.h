// shtc3.h - a tiny driver for the Sensirion SHTC3 temperature/humidity sensor.
//
// It's short enough to read in one sitting, and shows the usual I2C pattern:
// send a 2-byte command, wait, read bytes back, check a CRC.
// Datasheet: https://sensirion.com/products/catalog/SHTC3
#pragma once
#include "driver/i2c_master.h"
#include "esp_err.h"

#define SHTC3_ADDR 0x70

// Registers the sensor on an existing I2C bus. Call once.
esp_err_t shtc3_init(i2c_master_bus_handle_t bus);

// Takes one measurement: temperature in degrees Celsius, humidity in %.
// Returns ESP_ERR_INVALID_CRC if the data got garbled on the wire.
esp_err_t shtc3_read(float *temp_c, float *humidity_pct);
