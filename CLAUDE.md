# CLAUDE.md

Firmware for an Elecrow CrowPanel ESP32-S3 5.79" e-paper (792×272, b/w) showing SL buses from
Skälby idrottsplats, train disturbances (lines 43/43X, Barkarby) and SMHI weather for Järfälla.
Full description, architecture and power strategy: `README.md`. API details: `docs/api-notes.md`.

## Commands

`pio` is not on PATH here: use `~/.platformio/penv/bin/pio`.

```sh
pio test -e native                 # all host tests (must pass before commit)
pio test -e native -f test_xxx     # one suite
pio run -e crowpanel -t upload     # build + flash (CH340, /dev/cu.usbserial-*)
pio device monitor                 # serial log, 115200
tools/format.sh [--check]          # clang-format (CI runs --check)
tools/render_previews.sh           # screens → previews/*.png
tools/update_snapshots.sh          # re-record test/snapshots/*.pbm after intended UI change
```

## Rules

- **Never commit real Wi-Fi credentials.** `include/secrets.h` is git-ignored; check it is not
  staged before every commit. The build must work without it.
- Every tunable value and all Swedish UI strings live in `include/config.h`.
- Pure logic (`src/app`, `bus`, `weather`, `timeutil`, `ui`) has no Arduino dependency and is
  tested on the host. Hardware code lives only in `src/platform/` behind `src/app/interfaces.h`.
- UI is Swedish; fonts must cover å ä ö é °. Logisoso58 lacks å/Å: digits, minus and ° only.
- `app::PersistentState` (RTC memory) must stay trivially constructible and within its size cap.
- Run format check + native tests + firmware build before committing; commit in small steps.
- This machine's global git hooksPath is broken; the repo uses `core.hooksPath=.git/hooks`.

## Status (2026-12-06)

- Milestones M1–M8 done and pushed (`git@github.com:Modig/crowpanel-bus-weather.git`, main).
- M7 (deep sleep, button wake, backoff) and M8 (WiFiManager portal, NVS credentials) are not
  yet verified on the device.
- User reported a failing CI test once; it could not be reproduced (CI passes in a Linux
  container). Ask for the log if it comes up again.
- Owner preferences: next 4–5 buses regardless of line; moon instead of sun at night; footer
  shows the deviation header; deviation threshold `importance_level` ≥ 6; no battery fitted.
