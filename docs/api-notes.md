# API and hardware notes

Findings from milestone M2 (fetched 2026-12-05). The fixtures in `test/fixtures/` are real
responses from that day.

## SL Transport API — departures

- `GET https://transport.integration.sl.se/v1/sites?expand=true` returns all ~6 500 sites
  (1.6 MB). It's used once, by hand, to look up IDs:
  - **5856 "Skälby idrottsplats"** (SKIP), stop area 51430 (BUSTERM).
  - **5809 "Barkarby station"**, stop areas 6051 (RAILWSTN) and 55200 (BUSTERM).
    9703 "Barkarby" (BKB) returns the same departures.
- `GET /sites/5856/departures?transport=BUS&forecast=60` is about 3 KB. Fields used:
  - `line.designation`, `direction_code` (1/2), `destination`
  - `scheduled`, `expected`: **Stockholm local time without offset**, e.g.
    `"2026-12-05T13:29:23"`
  - `state` (e.g. `EXPECTED`; cancelled departures use another state)
  - `display` (`"7 min"`, `"13:56"`): cross-check only.
- Only line 541 served the stop at the time of fetching.

## SL Deviations API

- `GET https://deviations.integration.sl.se/v1/messages?site=5809&transport_mode=TRAIN` returned
  `[]`.
- The API also returns **recently expired** messages. A message with `publish.upto` 12:58 was
  still returned at 13:20, so the active-window check in our code is required.
- `publish.from` / `publish.upto` carry an offset, e.g. `"2026-12-05T12:01:14.953+01:00"`, and
  may include fractional seconds.
- `priority.importance_level`, `influence_level`, `urgency_level`: the documentation only calls
  them sort hints ("when in doubt, use importance_level"). Observed values: 2 = broken lift,
  5 = closed station exit, 7 = delays due to track fault. Higher = more important.
- `message_variants[].header` is the short text we show. `details` is the long text.
- `scope.lines[].designation` / `scope.stop_areas[]` say what is affected. A disruption
  elsewhere on line 43 (e.g. Hemfosa–Segersäng) is *not* returned for `site=5809`.
- **Decision:** fetch `?transport_mode=TRAIN` (all commuter-train messages, ~5 KB) and filter
  locally on line designations **43 and 43X** or Barkarby's rail stop area 6051. `/v1/lines`
  lists no line 43X (only 40, 41, 42, 43, 44, 48), so filtering by line ID isn't possible;
  matching the designation string catches 43X if SL uses it in a message scope.

## SMHI SNOW1g v1

- `GET .../snow1g/version/1/parameter.json` lists the parameters
  (`test/fixtures/smhi_snow1g_parameters.json`). Missing value = 9999 for all of them.
- Point request with `?timeseries=16&parameters=...` is about 5.5 KB (`timeseries=5` was about
  2 KB; the full forecast is 76 KB, 92 steps). Steps are hourly well beyond the 16 we fetch.
- `time` is UTC (`Z`) and marks the **end** of the step's interval; `intervalParametersStartTime`
  is its start. The series starts at the hour of `referenceTime`, so the first step usually
  covers the current hour but can be the one that just ended (fetched 11:11Z with
  `referenceTime` 10:45Z, the first step was 10–11Z:
  `test/fixtures/smhi_snow1g_jarfalla_2026-12-06.json`).
- **Decision:** show the current hour plus +3, +6 and +12 h. Fetch 16 steps: 13 for the display,
  one for a possibly already-past first step, two spare so an old download survives failed
  refreshes.
- Parameters used:

| name | unit | notes |
|------|------|-------|
| `air_temperature` | °C | |
| `wind_speed`, `wind_speed_of_gust` | m/s | |
| `wind_from_direction` | degrees | |
| `cloud_area_fraction` | oktas (0–8) | |
| `precipitation_amount_mean` | kg/m² = mm | per hour |
| `predominant_precipitation_type_at_surface` | category | table below |
| `thunderstorm_probability` | % | |
| `symbol_code` | 1–27 | table below |

- `precipitation_frozen_part` is -9 when there is no precipitation (not used).

**Precipitation type** (`predominant_precipitation_type_at_surface`): 0 none, 1 rain,
2 thunderstorm, 3 freezing rain, 4 mixed/ice, 5 snow, 6 wet snow, 7 mixture of rain and snow,
8 ice pellets, 9 graupel, 10 hail, 11 drizzle, 12 freezing drizzle.

**Weather symbol** (`symbol_code`): 1 clear sky, 2 nearly clear sky, 3 variable cloudiness,
4 halfclear sky, 5 cloudy sky, 6 overcast, 7 fog, 8/9/10 light/moderate/heavy rain showers,
11 thunderstorm, 12/13/14 light/moderate/heavy sleet showers, 15/16/17 light/moderate/heavy snow
showers, 18/19/20 light/moderate/heavy rain, 21 thunder, 22/23/24 light/moderate/heavy sleet,
25/26/27 light/moderate/heavy snowfall.

Source: <https://opendata.smhi.se/metfcst/snow1gv1/parameters>

## Hardware (Elecrow schematic, DIS08792E)

- Buttons: EXIT IO1, MENU IO2, rotary DOWN IO4, PRESS ("CONF") IO5, UP IO6. Each has an
  **external 4.7 kΩ pull-up to 3V3**, so ext1 wake-up (any low) needs no internal pull-ups.
- IO7 = `LCD_3.3_CTL`, the e-paper power switch. IO41 = power LED.
- **No battery voltage sensing:** the `BAT` net only connects to the battery connector, the
  charger and the power-path MOSFET; no ESP32 pin. The battery indicator (5.4) is not
  implemented.
