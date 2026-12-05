#!/bin/sh
# Renders every sample screen to previews/*.png (host only, nothing is flashed).
# Uses the same pure UI code as the firmware, compiled for this computer.
set -eu
cd "$(dirname "$0")/.."

PIO="${PIO:-$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")}"
"$PIO" pkg install -e native >/dev/null  # fetches ArduinoJson for the include path

BUILD=.pio/preview
mkdir -p "$BUILD" previews
# shellcheck disable=SC2046
c++ -std=c++17 -O1 -ffp-contract=off -Wall -Wextra \
    -Iinclude -Isrc -I.pio/libdeps/native/ArduinoJson/src \
    -DFIXTURE_DIR="\"$PWD/test/fixtures\"" \
    $(find src -name '*.cpp' -not -path 'src/platform/*' -not -name main.cpp) \
    tools/preview/render_previews.cpp -o "$BUILD/render_previews"
"$BUILD/render_previews" previews
