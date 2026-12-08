// net.h - joining WiFi and setting the clock from the internet.
#pragma once
#include <stdbool.h>
#include <stdint.h>

// Connects to a 2.4 GHz WiFi network. Returns true once we have an IP
// address, false if that didn't happen within timeout_ms.
bool net_wifi_connect(const char *ssid, const char *password, uint32_t timeout_ms);

// Disconnects and turns the radio off (saves power before deep sleep).
void net_wifi_stop(void);

// Sets the local time zone as a fixed offset from UTC, in seconds
// (e.g. -18000 for US Eastern in winter). Call on every boot: the setting
// lives in RAM, which deep sleep wipes. The clock itself keeps running.
void net_set_utc_offset(int32_t offset_seconds);

// Asks an internet time server for the time (needs WiFi). Waits up to
// timeout_ms. The ESP32 keeps counting time through deep sleep afterwards.
bool net_sync_clock(uint32_t timeout_ms);

// True once the clock has been set at least once (any time after 2023).
bool net_clock_is_set(void);
