#!/bin/sh
# Re-records the rendering snapshot references (test/snapshots/*.pbm) after an
# intentional UI change. Review the diff with tools/render_previews.sh first!
set -eu
cd "$(dirname "$0")/.."
PIO="${PIO:-$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")}"
UPDATE_SNAPSHOTS=1 "$PIO" test -e native -f test_ui_snapshots
