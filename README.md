# Bus & Weather e-paper display

Firmware for the Elecrow CrowPanel ESP32-S3 5.79" e-paper display (DIS08792E). It shows live
bus departures from Skälby idrottsplats and a weather forecast for Järfälla.

> Work in progress — this README is completed in milestone M8.

## Build, flash, test

Requires [PlatformIO](https://platformio.org/) (CLI, or the VS Code extension).

```sh
pio run -e crowpanel -t upload   # build and flash the device
pio device monitor               # serial log (115200 baud)
pio test -e native               # host unit tests (never flashed to the device)
```

## Wi-Fi credentials

For development, copy `include/secrets.example.h` to `include/secrets.h` and fill in your SSID
and password. `secrets.h` is git-ignored and must never be committed.

## Layout

| Path | Contents |
|------|----------|
| `include/config.h` | Every tunable value: pins, intervals, IDs, UI strings |
| `src/` | Firmware. Pure logic everywhere except `src/platform/` (hardware) and `main.cpp` |
| `test/` | Native unit tests (Unity) and fixtures |
| `tools/` | Host tools, e.g. rendering screens to PNG |
