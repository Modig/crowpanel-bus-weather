#!/bin/sh
# Formats all C++ sources with .clang-format (generated font data excluded).
# Usage: tools/format.sh          rewrite files
#        tools/format.sh --check  fail if anything is unformatted (used by CI)
set -eu
cd "$(dirname "$0")/.."
CLANG_FORMAT="${CLANG_FORMAT:-clang-format}"
FILES=$(find src test tools include -name '*.cpp' -o -name '*.h' | grep -v u8g2_font_data)
if [ "${1:-}" = "--check" ]; then
    # shellcheck disable=SC2086
    "$CLANG_FORMAT" --dry-run --Werror $FILES
else
    # shellcheck disable=SC2086
    "$CLANG_FORMAT" -i $FILES
fi
