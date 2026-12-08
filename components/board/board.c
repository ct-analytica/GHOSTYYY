#include "board.h"

#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "board";

static i2c_master_bus_handle_t s_i2c;

static void set_output(int pin, int level) {
  gpio_config_t cfg = {.pin_bit_mask = 1ULL << pin, .mode = GPIO_MODE_OUTPUT};
  gpio_config(&cfg);
  gpio_set_level(pin, level);
}

void board_init(void) {
  // After deep sleep these pins are still "held" (frozen) from before we
  // slept. Release them so we can change them again.
  gpio_hold_dis(PIN_VBAT_LATCH);
  gpio_hold_dis(PIN_EPD_PWR);
  gpio_hold_dis(PIN_AUDIO_PWR);
  gpio_deep_sleep_hold_dis();

  set_output(PIN_VBAT_LATCH, 1);  // stay powered when running on battery
  // Audio codec power ON (active-low), even though we never play sound.
  // The codec sits on the same I2C wires as the SHTC3 sensor. Left unpowered,
  // it drags those wires toward ground and the sensor can't be heard.
  // board_deep_sleep() switches it back off.
  set_output(PIN_AUDIO_PWR, 0);
  set_output(PIN_EPD_PWR, 0);     // e-paper ON (active-low)
  // Let both supplies settle. +1 tick: the tick is 10 ms and a 1-tick delay
  // can end almost at once, so this guarantees at least 10 ms.
  vTaskDelay(pdMS_TO_TICKS(10) + 1);

  i2c_master_bus_config_t bus = {
      .i2c_port = I2C_NUM_0,
      .sda_io_num = PIN_I2C_SDA,
      .scl_io_num = PIN_I2C_SCL,
      .clk_source = I2C_CLK_SRC_DEFAULT,
      .glitch_ignore_cnt = 7,
      .flags.enable_internal_pullup = true,
  };
  ESP_ERROR_CHECK(i2c_new_master_bus(&bus, &s_i2c));
}

i2c_master_bus_handle_t board_i2c_bus(void) { return s_i2c; }

float board_battery_volts(void) {
  // GPIO4 is channel 3 of ADC unit 1. 12 dB attenuation lets the pin
  // measure up to about 3.1 V.
  adc_oneshot_unit_handle_t adc;
  adc_oneshot_unit_init_cfg_t unit = {.unit_id = ADC_UNIT_1};
  if (adc_oneshot_new_unit(&unit, &adc) != ESP_OK) return 0;
  adc_oneshot_chan_cfg_t chan = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
  adc_oneshot_config_channel(adc, ADC_CHANNEL_3, &chan);

  // "Calibration" converts raw readings to millivolts using factory data
  // burned into this particular chip.
  adc_cali_handle_t cali = NULL;
  adc_cali_curve_fitting_config_t cc = {
      .unit_id = ADC_UNIT_1, .chan = ADC_CHANNEL_3,
      .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
  bool have_cali = adc_cali_create_scheme_curve_fitting(&cc, &cali) == ESP_OK;

  int total_mv = 0, n = 0;
  for (int i = 0; i < 8; i++) {  // average a few: single readings are noisy
    int raw, mv;
    if (adc_oneshot_read(adc, ADC_CHANNEL_3, &raw) != ESP_OK) continue;
    if (have_cali) adc_cali_raw_to_voltage(cali, raw, &mv);
    else mv = raw * 3100 / 4095;  // rough fallback
    total_mv += mv;
    n++;
  }
  if (have_cali) adc_cali_delete_scheme_curve_fitting(cali);
  adc_oneshot_del_unit(adc);
  if (n == 0) return 0;
  return (total_mv / (float)n) * 2.0f / 1000.0f;  // x2 undoes the 1:2 divider
}

int board_battery_percent(void) {
  float v = board_battery_volts();
  ESP_LOGI(TAG, "battery %.2f V", v);
  if (v < 2.5f || v > 4.35f) return -1;  // no battery, or USB only
  // Rough single-cell Li-ion curve: 3.3 V is empty, 4.15 V is full.
  float pct = (v - 3.3f) / (4.15f - 3.3f) * 100.0f;
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return (int)pct;
}

bool board_woke_by_button(void) {
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
  // Newer ESP-IDF reports every reason at once, as bits in a number.
  return esp_sleep_get_wakeup_causes() & (1UL << ESP_SLEEP_WAKEUP_EXT0);
#else
  return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
#endif
}

void board_deep_sleep(uint32_t seconds) {
  gpio_set_level(PIN_EPD_PWR, 1);    // panel off; the picture stays anyway
  gpio_set_level(PIN_AUDIO_PWR, 1);  // codec off: nothing uses I2C while asleep

  // Freeze the latch HIGH (and both power switches OFF) through deep sleep.
  // Without this the battery latch would drop and the board would turn off.
  gpio_hold_en(PIN_VBAT_LATCH);
  gpio_hold_en(PIN_EPD_PWR);
  gpio_hold_en(PIN_AUDIO_PWR);
  gpio_deep_sleep_hold_en();

  // Wake on the timer, or early when BOOT (GPIO0) is pressed (pulled LOW).
  esp_sleep_enable_timer_wakeup((uint64_t)seconds * 1000000ULL);
  esp_sleep_enable_ext0_wakeup(PIN_BTN_BOOT, 0);
  rtc_gpio_pullup_en(PIN_BTN_BOOT);
  rtc_gpio_pulldown_dis(PIN_BTN_BOOT);

  ESP_LOGI(TAG, "sleeping for %lu s", (unsigned long)seconds);
  esp_deep_sleep_start();
}
