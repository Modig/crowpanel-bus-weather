# Bus & Weather e-paper display

Battery-friendly firmware for the **Elecrow CrowPanel ESP32-S3 5.79" e-paper display**
(DIS08792E, 792 × 272, black/white). It shows the next buses from **Skälby idrottsplats**,
commuter-train disturbances on lines **43/43X** and at **Barkarby**, and an hourly weather
forecast for **Järfälla** with friendly illustrations. All text is in Swedish.

| Bus mode | Weather mode | Weather at night |
|---|---|---|
| ![Bus screen](docs/images/bus.png) | ![Weather screen](docs/images/weather.png) | ![Night](docs/images/weather_night.png) |

The images are rendered on a computer by the same code that runs on the device, so they match
the e-paper pixel for pixel.

---

## Quick start

Requires [PlatformIO](https://platformio.org/): the CLI, or the PlatformIO IDE extension for
VS Code.

```sh
pio run -e crowpanel -t upload   # build and flash (USB-C, CH340 serial port)
pio device monitor               # serial log, 115200 baud
pio test -e native               # all unit tests, on this computer (never flashed)
tools/render_previews.sh         # render every screen to previews/*.png
```

In VS Code, use the PlatformIO toolbar: **→** Upload, **🔌** Serial Monitor, **✓** Build.

If the upload can't connect: hold **BOOT**, tap **RESET**, release **BOOT**, then upload again.
The upload port is matched with a wildcard (`/dev/cu.usbserial-*`) because its number depends
on the USB socket.

## Wi-Fi setup

The display needs a 2.4 GHz Wi-Fi network.

1. **First boot**, or hold **EXIT for 5 seconds** while the device starts or wakes: the screen
   shows *"Anslut till Wi-Fi BusDisplay-Setup och öppna 192.168.4.1"*.
2. On a phone, join the Wi-Fi network **BusDisplay-Setup** and open **http://192.168.4.1** (it
   usually opens by itself). Choose your network and enter the password.
3. The device tests the credentials, stores them in flash (NVS) and restarts.

The portal closes after **5 minutes**. If the device already had Wi-Fi settings it carries on
with them. If it has none, it shows *"Wi-Fi saknas"* and sleeps until a button is pressed.

**For development** you can skip the portal: copy `include/secrets.example.h` to
`include/secrets.h` and fill in SSID and password. `secrets.h` is git-ignored, is only used when
nothing is stored in NVS, and the firmware builds without it. **Never commit real credentials.**

## Using it

| Input | In bus mode | In weather mode |
|---|---|---|
| MENU | Restart bus mode (another 10 min) | Bus mode for 10 min |
| Rotary PRESS | Restart bus mode (another 10 min) | Bus mode for 10 min |
| EXIT | Weather mode | Bus mode for 10 min |
| Rotary UP / DOWN | Weather mode | Bus mode for 10 min |
| EXIT held 5 s at start-up | Wi-Fi setup portal | Wi-Fi setup portal |

- **Bus mode** starts at power-up and after button presses. It refreshes every **30 s** for
  **10 minutes**, then switches to weather mode by itself.
  - **The table:** the next departures soonest first, whatever the line (only line 541 serves
    this stop). Minutes are rounded down, and anything under a minute shows **"Nu"**.
  - **Header:** the time of the last successful update.
  - **Footer:** a warning triangle and message appear when there is an active, important
    disturbance on commuter lines 43/43X or at Barkarby station.
- **Weather mode**:
  - **Large:** the current hour's temperature and illustration (sun, cloud, umbrella, snowman,
    lightning, fog; moon versions at night).
  - **Details:** wind with gusts, cloud cover, precipitation, and thunder from 10 %.
  - **Strip:** the forecast 3, 6 and 12 hours ahead (e.g. at 13:05: 16:00, 19:00, 01:00).
  - **Updates:** once an hour, just after the full hour.
- **Offline:** if Wi-Fi or an API fails, the last data stays on screen with an inverted
  **"Offline · Uppdaterad 13:10 (12 min sedan)"** marker. Bus minutes are always recomputed from
  the stored departure times, so they never count from stale numbers.

## Power strategy

The device is built to run on a LiPo battery. What it does:

- **Deep sleep between every wake-up**, including the 30-second bus refreshes.
  - **Trade-off:** in bus mode the Wi-Fi fetch (roughly 1–2 s at ~100 mA) dominates the energy
    use, so light sleep in between would save almost nothing. Deep sleep gives a single, simple
    code path.
  - **Wake sources:** the RTC timer (next scheduled update) and **ext1** on the five buttons
    (GPIO 1, 2, 4, 5, 6; all RTC-capable, active low, with external 4.7 kΩ pull-ups).
- **Only one struct survives sleep:** `gPersistent` (`app::PersistentState`, 3.6 KB of the
  8 KB RTC memory). It holds mode, bus session, last data, what the screen shows and the Wi-Fi
  shortcut. The format is versioned and CRC-checked; anything invalid means a fresh start.
- **Wi-Fi only while fetching:** connect → fetch → `WiFi.disconnect(true)` + `WIFI_OFF`. The
  access point (BSSID) and channel are cached so reconnects skip the scan. Timeout 10 s.
- **Fetch only what's due:** bus every 30 s in bus mode, disturbances every 5 min, weather once
  per hour (about 5.5 KB: only 16 hours and 9 parameters). NTP time sync only while Wi-Fi is up
  anyway, at most every 6 hours; the ESP32 keeps time through deep sleep.
- **Retry backoff:** after failures, timer wakes wait 30 s → 1 → 2 → 5 → 10 min before the
  next network attempt. The bus countdown keeps updating offline. A button press always tries
  at once.
- **Redraw only on change:** each screen is described by a small view model. If it equals the
  one on the panel, nothing is refreshed.
  - **Partial refreshes** handle normal updates (fast, no flashing).
  - **Full refreshes** happen after every 10 partials and on every mode switch, to clear
    ghosting.
- **Panel power off:** after each refresh the controllers go to sleep and the panel power rail
  (GPIO7) is cut and held low during deep sleep. E-paper keeps its image without power.
- **CPU at 80 MHz**, raised to 160 MHz only while Wi-Fi/TLS is active, so the radio is on for
  less time.

I haven't measured the current draw. A USB power meter on a full bus session and on an hour
in weather mode would show where the energy goes.

**Battery indicator:** not implemented. The board's schematic shows that the battery voltage
(`BAT` net) reaches only the charger, the power-path MOSFET and the connector, not any ESP32
pin, so the firmware can't measure it.

**Debugging:** set `config::power::kUseDeepSleep = false` to keep the device awake (polling the
buttons) so the serial log runs continuously.

## Data sources

All free, no API keys. Details, IDs and code tables are in [docs/api-notes.md](docs/api-notes.md).

| What | API | Notes |
|---|---|---|
| Departures | SL Transport `…/v1/sites/5856/departures?transport=BUS` | `expected` time (real-time) with fallback to `scheduled`; times are Stockholm local time |
| Disturbances | SL Deviations `…/v1/messages?transport_mode=TRAIN` | Filtered locally: lines 43/43X or Barkarby (stop area 6051), currently active, `importance_level` ≥ 6 |
| Weather | SMHI SNOW1g v1 point forecast, Järfälla (59.42, 17.83) | `timeseries=16` and only the 9 parameters shown |

**HTTPS without certificate validation** (`WiFiClientSecure::setInsecure()`). The data is
public and read-only, and this avoids maintaining a certificate bundle that would eventually
expire on the device. The trade-off: someone on the same network could feed the display false
departure times.

## Architecture

```
wake-up ─► main.cpp ─► load PersistentState ─► EXIT held? ─► Wi-Fi portal
                                │
                                ▼
                        app::App::runCycle
   scheduler (mode, what to fetch, next wake) ─► fetch (Wi-Fi on/off)
   ─► view builder (strings, icons) ─► refresh policy ─► render to canvas ─► e-paper
                                │
                                ▼
                  save PersistentState ─► deep sleep (timer + buttons)
```

**Pure logic** has no Arduino dependencies and is tested on the host. **Hardware access** sits
behind small interfaces in `src/app/interfaces.h` (`INetwork`, `IDataSource`, `IClock`,
`IDisplay`, `ISleeper`); `src/platform/` implements them for the ESP32 and the tests use fakes.

| Path | Contents |
|---|---|
| `include/config.h` | **Every tunable value**: pins, intervals, IDs, thresholds, Swedish UI strings |
| `src/main.cpp` | Thin start-up: load state → (portal) → one cycle → save → sleep |
| `src/app/` | Scheduler state machine, refresh policy, app cycle, persistence, logging |
| `src/bus/` | SL departures parser and selection, deviations parser and filter |
| `src/weather/` | SMHI parser, hour selection, icon mapping, day/night |
| `src/timeutil/` | UTC ↔ Europe/Stockholm with DST, ISO-8601 parsing |
| `src/ui/` | 1-bit canvas, font renderer, icons, screens, view models and builders |
| `src/platform/` | ESP32 only: Wi-Fi, HTTPS, NTP, e-paper (GxEPD2), buttons, deep sleep, NVS, portal |
| `test/` | Unity tests, JSON fixtures (real API responses), snapshot images |
| `tools/` | PNG previews, snapshot update, formatting, font extraction |

**Why render ourselves instead of using the display library's drawing?** Every screen is drawn
into an in-memory 1-bit canvas by pure code, and the device only copies the finished frame to
the panel. That makes host previews and snapshot tests identical to the device. It also lets a
partial refresh after deep sleep re-create the previous frame from the stored view model
(27 KB of pixels wouldn't fit in RTC memory, the view model does).

## Tests

```sh
pio test -e native                       # 140 tests
pio test -e native -f test_scheduler     # one suite
```

Unity was chosen because it is PlatformIO's built-in framework: no extra dependency, and
`pio test` just works. The suites cover:

- **Parsing:** the real API responses saved on 2026-12-05, plus hand-made edge cases (missing
  fields, cancelled departures, SMHI's 9999 for missing values, å/ä/ö).
- **Time:** UTC ↔ Stockholm time across both DST switches, midnight, sunrise and sunset.
- **Logic:** departure selection, disturbance filtering, the icon table (all 27 SMHI codes),
  the scheduler (every row of the controls table), backoff, the redraw decision, persistence
  round trips and corruption, and wake-up mapping.
- **Rendering:** Swedish glyphs in every font, truncation and wrapping, table alignment, and
  **snapshot tests** comparing 13 screens pixel by pixel with `test/snapshots/*.pbm`.

After an intentional UI change, check `tools/render_previews.sh`, then re-record the snapshots
with `tools/update_snapshots.sh`. CI (GitHub Actions) checks formatting, runs the native tests
and builds the firmware on every push. Formatting: `tools/format.sh` (`--check` in CI).

## Fonts

Fonts come from [U8g2](https://github.com/olikraus/u8g2) 2.35.30 (Latin-1 `_tf` variants with
å ä ö é °). They were extracted with `tools/extract_u8g2_fonts.py` into
`src/ui/fonts/u8g2_font_data.cpp` and are decoded by our own renderer:

- **FreeUniversal** (`fur`/`fub`) for all text.
- **Logisoso 58** for the large temperature. Its å/Å glyphs are empty in U8g2, so it is only
  used for digits, minus and °, which a test checks.

Licences per font family are listed in U8g2's
[font group overview](https://github.com/olikraus/u8g2/wiki/fntgrp).

## Assumptions and limitations

- **Bus stop:** SL's departures endpoint returns about 6 departures however far ahead you ask.
  That is enough for the 5 rows, but late at night the list may reach less than an hour ahead.
- **Old rule kept:** "one row per line and direction" from the original brief is available
  behind `config::sl::kOneDeparturePerLineAndDirection` (off).
- **Importance threshold:** SL documents `importance_level` only as a sort hint. The threshold
  of 6 was chosen from observed messages (lift 2, closed exit 5, track fault 7).
- **Line 43X:** it has no line ID of its own in SL's API, so disturbances are matched on the
  line name.
- **Clock-change ambiguity:** a departure at an ambiguous local time during the October clock
  change is read as the first (summer time) occurrence.
- **Dark-hour icons:** sun icons switch to moon icons when the sun is below the horizon at
  Järfälla, calculated locally.
- **Slow wake-up:** when woken by a button, the first screen update takes a few seconds (Wi-Fi
  and fetch) before the new screen appears.
