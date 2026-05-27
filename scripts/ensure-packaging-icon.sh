#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ICON="${ROOT}/packaging/ascension-logs.png"

if [[ -f "${ICON}" ]]; then
  exit 0
fi

if command -v magick >/dev/null 2>&1; then
  magick -size 256x256 "xc:#1e1e2e" \
    -fill "#cba6f7" -gravity center -pointsize 72 -annotate 0 "AL" \
    "${ICON}"
elif command -v convert >/dev/null 2>&1; then
  convert -size 256x256 "xc:#1e1e2e" \
    -fill "#cba6f7" -gravity center -pointsize 72 -annotate 0 "AL" \
    "${ICON}"
else
  echo "Warning: could not generate packaging/ascension-logs.png (install ImageMagick)" >&2
  exit 0
fi
