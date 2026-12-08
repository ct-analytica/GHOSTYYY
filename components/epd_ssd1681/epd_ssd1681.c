#include "epd_ssd1681.h"

#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "epd";

#define EPD_W 200
#define EPD_H 200
#define EPD_BYTES (EPD_W * EPD_H / 8)

static epd_pins_t s_pins;
static spi_device_handle_t s_spi;

// Waveform table for a full refresh, from Waveshare's driver (WF_Full_1IN54).
// It describes the voltage pulses used to flip the particles. 153 bytes of
// table, then 6 bytes of related settings (see epd_set_lut below).
static const uint8_t LUT_FULL[159] = {
    0x80, 0x48, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x40, 0x48, 0x80, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x80, 0x48, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x40, 0x48, 0x80, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xA,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x8,  0x1,  0x0,  0x8, 0x1, 0x0, 0x2,
    0xA,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,
    0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x0, 0x0, 0x0,
    0x22, 0x17, 0x41, 0x0, 0x32, 0x20,
};

// ---------- low-level helpers ----------

// The BUSY pin is HIGH while the panel is working. Wait for it, but give up
// after a while so a disconnected panel can't hang the board forever.
static esp_err_t wait_busy(uint32_t timeout_ms) {
  int64_t start = esp_timer_get_time();
  while (gpio_get_level(s_pins.pin_busy) == 1) {
    if ((esp_timer_get_time() - start) / 1000 > timeout_ms) {
      ESP_LOGE(TAG, "panel stayed busy for %lu ms", (unsigned long)timeout_ms);
      return ESP_ERR_TIMEOUT;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  return ESP_OK;
}

// One SPI write. The DC pin tells the panel whether the bytes are a
// command (DC low) or data for that command (DC high).
static void spi_write(bool is_data, const uint8_t *bytes, size_t len) {
  gpio_set_level(s_pins.pin_dc, is_data ? 1 : 0);
  gpio_set_level(s_pins.pin_cs, 0);
  spi_transaction_t t = {.length = len * 8, .tx_buffer = bytes};
  ESP_ERROR_CHECK(spi_device_polling_transmit(s_spi, &t));
  gpio_set_level(s_pins.pin_cs, 1);
}

static void cmd(uint8_t c) { spi_write(false, &c, 1); }
static void data(uint8_t d) { spi_write(true, &d, 1); }

static void hw_reset(void) {
  gpio_set_level(s_pins.pin_rst, 1);
  vTaskDelay(pdMS_TO_TICKS(50));
  gpio_set_level(s_pins.pin_rst, 0);
  vTaskDelay(pdMS_TO_TICKS(20));
  gpio_set_level(s_pins.pin_rst, 1);
  vTaskDelay(pdMS_TO_TICKS(50));
}

static void set_lut(const uint8_t *lut) {
  cmd(0x32);  // write the waveform table
  spi_write(true, lut, 153);
  wait_busy(1000);
  cmd(0x3F); data(lut[153]);  // end option
  cmd(0x03); data(lut[154]);  // gate voltage
  cmd(0x04); data(lut[155]); data(lut[156]); data(lut[157]);  // source voltages
  cmd(0x2C); data(lut[158]);  // VCOM
}

// ---------- public API ----------

esp_err_t epd_init(const epd_pins_t *pins) {
  s_pins = *pins;

  // CS, DC and RST are outputs we drive by hand; BUSY is an input.
  gpio_config_t out = {
      .pin_bit_mask = (1ULL << pins->pin_cs) | (1ULL << pins->pin_dc) | (1ULL << pins->pin_rst),
      .mode = GPIO_MODE_OUTPUT,
  };
  ESP_ERROR_CHECK(gpio_config(&out));
  gpio_config_t in = {.pin_bit_mask = 1ULL << pins->pin_busy, .mode = GPIO_MODE_INPUT};
  ESP_ERROR_CHECK(gpio_config(&in));
  gpio_set_level(pins->pin_cs, 1);

  // SPI bus: the panel only listens (no MISO line). 10 MHz is well within spec.
  spi_bus_config_t bus = {
      .mosi_io_num = pins->pin_mosi,
      .miso_io_num = -1,
      .sclk_io_num = pins->pin_sck,
      .quadwp_io_num = -1,
      .quadhd_io_num = -1,
      .max_transfer_sz = EPD_BYTES,
  };
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  spi_device_interface_config_t dev = {
      .clock_speed_hz = 10 * 1000 * 1000,
      .mode = 0,
      .spics_io_num = -1,  // we toggle CS ourselves, like Waveshare's driver
      .queue_size = 1,
  };
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &s_spi));

  // Panel set-up, same order as Waveshare's EPD_Init().
  hw_reset();
  if (wait_busy(2000) != ESP_OK) return ESP_ERR_TIMEOUT;
  cmd(0x12);  // software reset
  if (wait_busy(2000) != ESP_OK) return ESP_ERR_TIMEOUT;

  cmd(0x01);  // driver output control: 200 gate lines, scan direction
  data(0xC7); data(0x00); data(0x01);
  cmd(0x11);  // data entry mode: X increments, Y decrements
  data(0x01);
  cmd(0x44);  // RAM X range, in bytes: 0..24
  data(0); data((EPD_W - 1) / 8);
  cmd(0x45);  // RAM Y range: 199 down to 0
  data((EPD_H - 1) & 0xFF); data((EPD_H - 1) >> 8); data(0); data(0);
  cmd(0x3C);  // border waveform
  data(0x01);
  cmd(0x18);  // use the built-in temperature sensor
  data(0x80);
  cmd(0x22);  // load temperature + waveform settings
  data(0xB1);
  cmd(0x20);
  cmd(0x4E);  // RAM X address counter = 0
  data(0);
  cmd(0x4F);  // RAM Y address counter = 199
  data((EPD_H - 1) & 0xFF); data((EPD_H - 1) >> 8);
  if (wait_busy(2000) != ESP_OK) return ESP_ERR_TIMEOUT;

  set_lut(LUT_FULL);
  return ESP_OK;
}

esp_err_t epd_show(const uint8_t *framebuffer) {
  cmd(0x24);  // write black/white RAM
  spi_write(true, framebuffer, EPD_BYTES);
  cmd(0x22);  // display update control: full refresh with our waveform
  data(0xC7);
  cmd(0x20);  // go!
  return wait_busy(10000);
}

void epd_sleep(void) {
  cmd(0x10);  // deep sleep mode 1 (keeps RAM, ~1 uA)
  data(0x01);
  vTaskDelay(pdMS_TO_TICKS(10));
}
