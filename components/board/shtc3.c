#include "shtc3.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rom/ets_sys.h"

// Commands from the SHTC3 datasheet, section 5.
#define CMD_WAKEUP 0x3517
#define CMD_SLEEP 0xB098
#define CMD_MEASURE_T_FIRST 0x7866  // normal mode, no clock stretching
#define CMD_SOFT_RESET 0x805D

#define I2C_TIMEOUT_MS 200

static i2c_master_dev_handle_t s_dev;

// Waits AT LEAST ms milliseconds. Careful: FreeRTOS here ticks every 10 ms
// and pdMS_TO_TICKS() rounds down, so vTaskDelay(pdMS_TO_TICKS(15)) can
// return after as little as ~0 ms. The +1 tick makes the wait a minimum.
static void wait_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms) + 1); }

static esp_err_t send_cmd(uint16_t cmd) {
  uint8_t bytes[2] = {cmd >> 8, cmd & 0xFF};  // high byte first
  return i2c_master_transmit(s_dev, bytes, sizeof bytes, I2C_TIMEOUT_MS);
}

// CRC-8, polynomial 0x31, start value 0xFF (datasheet section 5.9).
static uint8_t crc8(const uint8_t *data, int len) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
  }
  return crc;
}

esp_err_t shtc3_init(i2c_master_bus_handle_t bus) {
  i2c_device_config_t cfg = {
      .dev_addr_length = I2C_ADDR_BIT_LEN_7,
      .device_address = SHTC3_ADDR,
      .scl_speed_hz = 100000,
  };
  esp_err_t err = i2c_master_bus_add_device(bus, &cfg, &s_dev);
  if (err != ESP_OK) return err;

  // Start from a known state, like Waveshare's demo does: wake it (it may
  // still be asleep from last time), then reset it.
  send_cmd(CMD_WAKEUP);
  ets_delay_us(300);  // waking up takes up to 240 microseconds
  err = send_cmd(CMD_SOFT_RESET);
  ets_delay_us(300);  // so does a reset
  return err;
}

static esp_err_t read_once(float *temp_c, float *humidity_pct) {
  esp_err_t err = send_cmd(CMD_WAKEUP);
  if (err != ESP_OK) return err;
  ets_delay_us(300);  // waking up takes up to 240 microseconds

  err = send_cmd(CMD_MEASURE_T_FIRST);
  if (err != ESP_OK) return err;
  wait_ms(15);  // a measurement takes up to 12.1 ms

  // 6 bytes come back: temp MSB, temp LSB, temp CRC, hum MSB, hum LSB, hum CRC.
  uint8_t buf[6];
  err = i2c_master_receive(s_dev, buf, sizeof buf, I2C_TIMEOUT_MS);
  send_cmd(CMD_SLEEP);  // back to ~0.3 uA either way
  if (err != ESP_OK) return err;
  if (crc8(&buf[0], 2) != buf[2] || crc8(&buf[3], 2) != buf[5]) return ESP_ERR_INVALID_CRC;

  uint16_t raw_t = (buf[0] << 8) | buf[1];
  uint16_t raw_h = (buf[3] << 8) | buf[4];
  *temp_c = -45.0f + 175.0f * raw_t / 65536.0f;  // datasheet formulas
  *humidity_pct = 100.0f * raw_h / 65536.0f;
  return ESP_OK;
}

esp_err_t shtc3_read(float *temp_c, float *humidity_pct) {
  esp_err_t err = ESP_FAIL;
  for (int attempt = 0; attempt < 3; attempt++) {  // shrug off one-off glitches
    err = read_once(temp_c, humidity_pct);
    if (err == ESP_OK) break;
    wait_ms(20);
  }
  return err;
}
