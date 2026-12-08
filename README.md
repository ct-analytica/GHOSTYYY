# GHOSTYYY

This is my first project playing with the ESP32. I, luckily, had a lot of help
from the Waveshare web-page and the examples that they promoted. This is a
nifty little weather buddy, and I hope to build upon it in the future. Maybe
leaving this weather capability as the sleep screen and using it mainly as an
assistant of sorts, and restructuring into Rust so I'm a bit more comfortable.

Also, for those curious, I used the **ESP-IDF: Explorer** plug-in. Seeing as
this is my first time making a project like this, I expect to tinker with other
options in the future.

![GHOSTYYY showing the indoor and outdoor weather](docs/mockup.png)

> **If you decide to copy this, be sure to keep an eye out for bugs and don't
> share your private config file!** You don't want folks seeing your WiFi
> password, location, etc. Stay safe out there, traveler.

## What it does

GHOSTYYY runs on the **Waveshare ESP32-S3-ePaper-1.54 (V2)**, a little
200 × 200 black-and-white e-paper board. It shows:

- **Indoor** temperature and humidity, from the board's own SHTC3 sensor.
- **Outdoor** weather from [Open-Meteo](https://open-meteo.com) (free, no API
  key): now, today's high/low and chance of rain, and the next 9 hours in
  3-hour steps.
- **The ghost**, my own *super fancy intricate* pixel art, hanging out in the lower-left corner.

It refreshes every 15 minutes and deep-sleeps in between, so it can run on the
battery.

It's written in plain C on Espressif's own framework, **ESP-IDF**, and compiled
with **v6.1.1**. No Arduino and no third-party drivers: the e-paper driver,
sensor driver and graphics are all small enough to read in this repo.

---

## What's in here

```
CMakeLists.txt          top-level ESP-IDF project file
sdkconfig.defaults      board settings (4 MB flash, USB serial, partition size)
main/
  main.c                wake -> read sensor -> fetch forecast -> draw -> sleep
  config.example.h      template for your WiFi + location  -> copy to config.h
components/             ESP-IDF builds every folder in here as a component
  board/                everything specific to this board's wiring
    board_pins.h        GPIO map (checked against Waveshare's demo code)
    board.c             power latch, battery voltage, I2C bus, deep sleep
    shtc3.c             ~60-line driver for the temperature/humidity sensor
  epd_ssd1681/          e-paper driver (SPI), from Waveshare's V2 code
  net/                  WiFi connect, internet time, time zone
  weather/              Open-Meteo download (open_meteo.c) + parsing (open_meteo_parse.c)
  panel_ui/             drawing only: plain C, no ESP-IDF calls
    gfx.c               1-bit graphics: pixels, rectangles, bitmaps, text
    gfxfont.h           the bitmap font format
    panel_state.h       the data a screen draws (one plain struct)
    screen.h            the "interface" every screen implements
    weather_screen.c    the layout of this panel
    include/fonts/      the 4 fonts, converted to bitmap fonts
    include/icons.h, ghost.h   pixel art, generated from assets/art/*.png
  cjson/                cJSON 1.7.18 JSON parser (MIT), copied in unchanged
assets/                 original fonts, Ghostyyy_Weather.png, weather icon PNGs
tools/                  Python converters + simulator/test scripts
sim/                    desktop simulator and parser test
docs/                   FONTS.md, mockups
```

**Why it's split up like this:** each folder in `components/` does one
job and lists what it depends on in its `CMakeLists.txt` (`REQUIRES ...`).
`panel_ui` only draws: `main.c` gathers data into a `panel_state_t` and hands
it to a `screen_t`. That's what lets the simulator draw the exact same screen
on your computer, and it's the hook for the assistant idea later: a
`listening_screen` or `answer_screen` is just another `screen_t`, and this
weather screen becomes the idle screen.

---

## Setup, step by step

I used VSCodium with the **ESP-IDF** extension, so that's what these steps
follow. VS Code works the same way. Be sure to install the extension and let it
set up ESP-IDF before you start.

### 1. Open the project

**File → Open Folder…** and choose this folder (the one with the top-level
`CMakeLists.txt`).

### 2. Add your WiFi and location

1. In `main/`, copy `config.example.h` and name the copy **`config.h`**.
2. Fill in `WIFI_SSID`, `WIFI_PASSWORD`, `LATITUDE`, `LONGITUDE`.
   - Your WiFi must be **2.4 GHz**. The ESP32-S3 can't join 5 GHz networks.
   - Latitude/longitude: right-click your town in Google Maps or
     OpenStreetMap and copy the two numbers.
3. Set `USE_FAHRENHEIT` and `USE_24H_CLOCK` the way you like.

`config.h` is in `.gitignore`, so your password stays out of git. The `build/`
folder is ignored too, and be sure not to share it either: your WiFi password
gets compiled into the firmware.

If you forget to create `config.h`, the build stops with a message telling you to.

### 3. Pick the chip and port

The ESP-IDF extension has a row of buttons in the blue status bar at the
bottom of the window. Hover over each one to see its name.

1. **Set Espressif Device Target** (chip icon) → choose **esp32s3**, then
   **ESP32-S3 chip (via builtin USB-JTAG)**.
2. Plug the board's USB-C port into your computer with a **data** cable.
3. **Select Port to Use** (plug icon) → pick the new port
   (`COMx` on Windows, `/dev/ttyACM0` on Linux, `/dev/cu.usbmodem…` on Mac).
4. If asked for a flash method, choose **UART**.

### 4. Build, flash, watch

Click **Build, Flash and Monitor** (the 🔥 flame). The first build compiles
all of ESP-IDF, so it takes a few minutes; later builds are quick.

Prefer the terminal? Open **ESP-IDF: Open ESP-IDF Terminal** from the
command palette (Ctrl+Shift+P) and run:

```bash
idf.py set-target esp32s3     # once
idf.py build flash monitor    # every time
```

(Press **Ctrl+]** to leave the monitor.)

If flashing can't find the board: hold **BOOT**, tap **RESET** (or unplug
and replug), let go of **BOOT**, and flash again. That forces the chip into
its USB download mode.

On each wake the monitor shows something like:

```
I (312) panel: wake #1
I (330) board: battery 4.05 V
I (352) panel: indoor 21.4 C, 41 %RH
I (2104) net: got IP 192.168.1.57
I (2110) open_meteo: GET http://api.open-meteo.com/v1/forecast?...
I (2533) open_meteo: got 2187 bytes
I (6410) board: sleeping for 742 s
```

Be sure to trim that `GET` line before you post a log anywhere. The full version
has your latitude and longitude in it.

The screen flashes black and white a few times while it refreshes. That's
normal for e-paper and clears leftover images ("ghosting").

The board's USB port disappears while it's asleep. To see the next wake in
the monitor, press **BOOT** (wakes it and refreshes now) or **RESET**.

---

## Daily use

- **Refreshes** every 15 minutes, lined up to :00, :15, :30, :45 (plus 20 s).
- **BOOT button:** press any time to refresh now.
- **No WiFi?** The screen keeps the last good forecast and shows **OLD**
  where the time normally goes. If there's no saved forecast yet, the outdoor
  area says **NO DATA** and why (e.g. `WIFI FAILED`, `HTTP 500`).
- **Battery icon** appears when running on battery and hides on USB-only power.
- **Upside down or sideways?** Change `DISPLAY_ROTATION` in `config.h` (0–3).
- **Indoor reads warm?** The sensor sits on the board near the chip. Compare
  with a room thermometer and set `INDOOR_TEMP_OFFSET`.

---

## Preview the screen on your computer

No board needed, and much faster than flashing:

```bash
bash tools/sim.sh            # -> sim_out/screen.png
bash tools/sim.sh offline    # -> sim_out/screen-offline.png (WiFi failed)
```

This compiles `components/panel_ui` with your computer's C compiler and
draws one frame with the fake weather in `sim/sim_main.c`. Needs `gcc` (or
`clang`) and Python 3 with Pillow (`pip install pillow`). On Windows use WSL,
or Git Bash with a gcc from MSYS2.

Here's what GHOSTYYY looks like when the WiFi drops:

![GHOSTYYY with no WiFi](docs/mockup-offline.png)

**Test the forecast parser:**

```bash
bash tools/test_parse.sh                 # uses sim/sample_open_meteo.json
bash tools/test_parse.sh my_reply.json   # or a real reply you saved
```

All the layout numbers are in `components/panel_ui/weather_screen.c`,
with a diagram of the layout in the comment at the top.

---

## Draw your own buddy

The ghost is mine, but yours doesn't have to be! To swap in your own art:

1. Draw it at **24 × 24 pixels** in pure black and white, with anti-aliasing
   turned off. The panel has no grey, and it shows your art at 2× size.
2. Save it as a PNG over `assets/art/Ghostyyy_Weather.png` (keep the name, since
   the code uses it).
3. Run `bash tools/build_art.sh`, which turns the PNG into
   `components/panel_ui/include/ghost.h`. It needs Pillow, same as the preview.
4. Run `bash tools/sim.sh` to see how it looks, then build and flash.

## Fonts

See **[docs/FONTS.md](docs/FONTS.md)** for which font does what, why each was
converted at its size, and the licenses. Be sure to read that last part before
you share or sell anything: Nightmare Codehack is free for personal,
non-commercial use only, and MineDings is non-commercial too.

---

## How it works

**Board facts** (from Waveshare's V2 demo code and schematic):

| What | Pins / address | Notes |
|---|---|---|
| E-paper (SSD1681) | SCK 12, MOSI 13, CS 11, DC 10, RST 9, BUSY 8 | Driver in `components/epd_ssd1681` |
| E-paper power | GPIO 6 | **Active-low**: LOW = on |
| I2C bus | SDA 47, SCL 48 | SHTC3 at 0x70, PCF85063 RTC at 0x51 |
| Battery latch | GPIO 17 | Must stay HIGH (and be *held* in deep sleep) or the board turns off on battery |
| Battery voltage | GPIO 4 (ADC1 channel 3) | Behind a 1:2 divider, so reading × 2 |
| Audio codec power | GPIO 42 | Active-low. On while awake (the codec shares the I2C bus with the SHTC3), off in sleep |
| Buttons | BOOT = GPIO 0, PWR = GPIO 18 | Both read LOW when pressed |

**The wake cycle** (`main/main.c`): every wake is a fresh boot, so the
whole program runs top to bottom in `app_main()`. Things that must survive
sleep (the last forecast, your UTC offset, a wake counter) live in
**RTC memory**, a small RAM that stays powered in deep sleep, marked with
`RTC_DATA_ATTR`. The chip's clock also keeps running in deep sleep, so once
it's set from the internet it stays right.

**Time zone:** Open-Meteo is asked for `timezone=auto`, and its reply
includes your UTC offset, which `net_set_utc_offset()` turns into a `TZ`
setting. You never configure a time zone. Daylight-saving changes are picked
up on the next refresh.

**Things worth reading in the code, if you're learning:**
- `components/net/net.c`: the event-group pattern ESP-IDF uses everywhere
  (a background driver signals your code through bits in a FreeRTOS event group).
- `components/epd_ssd1681/epd_ssd1681.c`: a real SPI device driver,
  command by command.
- `components/board/shtc3.c`: I2C plus a CRC check.
- `components/panel_ui/screen.h`: an "interface" in C (a struct of function pointers).
- `components/weather/open_meteo.c`: the `goto done` cleanup idiom.

**ESP-IDF version notes:** cJSON is included in the project because
ESP-IDF 6 removed its built-in copy. The only version-specific code is in
`board_woke_by_button()`. The code uses the newer I2C and ADC drivers, so it
needs ESP-IDF 5.2 or newer. It has only been compiled against 6.1.1.

## What's next

I hope to build upon this, so here's what I have in mind:

- Turn GHOSTYYY into an assistant of sorts, with the weather as the sleep screen.
- Restructure it into Rust, maybe with `esp-idf-hal`.
- Tinker with other tools besides the ESP-IDF plug-in.

And a few smaller ideas, if you'd like something to experiment with:

- Partial refresh (no black/white flash) for small updates like the clock.
- Use the PCF85063 RTC's alarm (GPIO 5) instead of the ESP32 timer.
- Log indoor readings to the microSD card.
- A different ghost for each kind of weather. `draw_ghost()` in
  `components/panel_ui/weather_screen.c` already receives the forecast.

## Credits

Fonts: Coder's Crux by NAL (CC BY 3.0); Nightmare Codehack by Chequered Ink
(free for personal use); Cubixcode by LeoXLeoxxxxx (free); MineDings by The
Dab Master (CC BY-NC-SA 3.0). Weather data by [Open-Meteo.com](https://open-meteo.com)
(CC BY 4.0). JSON parsing by [cJSON](https://github.com/DaveGamble/cJSON) (MIT).
E-paper init sequence and waveform from Waveshare's ESP32-S3-ePaper-1.54 examples.
Ghost art by me.
