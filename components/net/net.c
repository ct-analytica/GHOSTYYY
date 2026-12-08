#include "net.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"

static const char *TAG = "net";

// ESP-IDF's WiFi works with events: the driver runs in the background and
// calls our handler when something happens ("got an IP", "disconnected").
// The handler sets a bit in an event group, and net_wifi_connect() waits for
// that bit. This is a very common FreeRTOS pattern.
#define GOT_IP_BIT BIT0
static EventGroupHandle_t s_events;

static void on_wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
    esp_wifi_connect();
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    esp_wifi_connect();  // keep trying until the timeout in net_wifi_connect
  } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    ip_event_got_ip_t *ev = (ip_event_got_ip_t *)data;
    ESP_LOGI(TAG, "got IP " IPSTR, IP2STR(&ev->ip_info.ip));
    xEventGroupSetBits(s_events, GOT_IP_BIT);
  }
}

bool net_wifi_connect(const char *ssid, const char *password, uint32_t timeout_ms) {
  // NVS (flash storage) is where the WiFi driver keeps calibration data.
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    nvs_flash_init();
  }

  s_events = xEventGroupCreate();
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  esp_netif_create_default_wifi_sta();

  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&init));
  ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi_event, NULL));
  ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi_event, NULL));

  wifi_config_t cfg = {0};
  strncpy((char *)cfg.sta.ssid, ssid, sizeof cfg.sta.ssid - 1);
  strncpy((char *)cfg.sta.password, password, sizeof cfg.sta.password - 1);
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
  ESP_ERROR_CHECK(esp_wifi_start());

  EventBits_t bits = xEventGroupWaitBits(s_events, GOT_IP_BIT, pdFALSE, pdTRUE,
                                         pdMS_TO_TICKS(timeout_ms));
  return (bits & GOT_IP_BIT) != 0;
}

void net_wifi_stop(void) {
  esp_wifi_disconnect();
  esp_wifi_stop();
}

void net_set_utc_offset(int32_t offset_seconds) {
  // The C library wants a POSIX TZ string, and POSIX counts the offset
  // backwards: UTC-5 (US Eastern) is written "UTC5", UTC+1 is "UTC-1".
  int32_t a = offset_seconds < 0 ? -offset_seconds : offset_seconds;
  char tz[24];
  snprintf(tz, sizeof tz, "UTC%c%ld:%02ld", offset_seconds >= 0 ? '-' : '+',
           (long)(a / 3600), (long)((a % 3600) / 60));
  setenv("TZ", tz, 1);
  tzset();
}

bool net_sync_clock(uint32_t timeout_ms) {
  esp_sntp_config_t cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
  esp_netif_sntp_init(&cfg);
  bool ok = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(timeout_ms)) == ESP_OK;
  esp_netif_sntp_deinit();
  return ok;
}

bool net_clock_is_set(void) {
  return time(NULL) > 1700000000;  // after Nov 2023
}
