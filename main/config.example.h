// config.example.h - TEMPLATE for your private settings.
//
// 1. Copy this file to main/config.h (same folder).
// 2. Fill in your WiFi and location in config.h.
// config.h is listed in .gitignore, so your WiFi password never gets
// committed to git. Only this example file is shared.
#pragma once

// --- WiFi (2.4 GHz only: the ESP32-S3 can't see 5 GHz networks) ---
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"

// --- Location for the forecast ---
// Find yours by right-clicking a spot in Google Maps / OpenStreetMap.
// Two decimals (about 1 km) is plenty. North and East are positive.
// The example below is New York City.
#define LATITUDE 40.71
#define LONGITUDE -74.01

// --- Units ---
#define USE_FAHRENHEIT true  // false = Celsius
#define USE_24H_CLOCK false  // true = "15h" instead of "3PM"

// --- Refresh ---
// Minutes between refreshes. The board deep-sleeps in between.
// Open-Meteo updates "current" weather every 15 minutes.
#define REFRESH_MINUTES 15

// --- Display ---
// 0..3, each step turns the picture 90 degrees. If the screen comes out
// sideways or upside down on your desk, change this.
#define DISPLAY_ROTATION 0

// Indoor temperature correction, in your chosen unit. The sensor sits on the
// board near the chip, so it can read a little warm. Compare with a room
// thermometer and put the difference here (e.g. -1.5).
#define INDOOR_TEMP_OFFSET 0.0
