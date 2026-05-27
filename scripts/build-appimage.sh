#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="${1:-0.0.0}"
VERSION="${VERSION#v}"
RELEASE="${ROOT}/build/Release"
APPDIR="${ROOT}/build/AppDir"
OUTPUT="${ROOT}/AscensionLogs-x86_64.AppImage"

if [[ ! -x "${RELEASE}/AscensionLogs" ]]; then
  echo "Build the app first: cmake --build build" >&2
  exit 1
fi

APPIMAGETOOL="${APPIMAGETOOL:-}"
if [[ -z "${APPIMAGETOOL}" ]]; then
  APPIMAGETOOL="${ROOT}/build/appimagetool-x86_64.AppImage"
fi
if [[ ! -x "${APPIMAGETOOL}" ]]; then
  echo "Downloading appimagetool…" >&2
  mkdir -p "${ROOT}/build"
  curl -fsSL -o "${APPIMAGETOOL}" \
    "https://github.com/AppImage/AppImageKit/releases/download/continuous/appimagetool-x86_64.AppImage"
  chmod +x "${APPIMAGETOOL}"
fi

rm -rf "${APPDIR}"
mkdir -p "${APPDIR}"
cp -a "${RELEASE}/." "${APPDIR}/"
chmod +x "${APPDIR}/AscensionLogs"

cat > "${APPDIR}/AppRun" <<'EOF'
#!/bin/sh
APPDIR="$(dirname "$(readlink -f "$0" 2>/dev/null || realpath "$0" 2>/dev/null || echo "$0")")"
cd "${APPDIR}" || exit 1
export LD_LIBRARY_PATH="${APPDIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
exec "${APPDIR}/AscensionLogs" "$@"
EOF
chmod +x "${APPDIR}/AppRun"

cp "${ROOT}/packaging/ascension-logs.desktop" "${APPDIR}/ascension-logs.desktop"

ICON="${ROOT}/packaging/ascension-logs.png"
if [[ ! -f "${ICON}" ]]; then
  if command -v magick >/dev/null 2>&1; then
    magick -size 256x256 "xc:#1e1e2e" \
      -fill "#cba6f7" -gravity center -pointsize 72 -annotate 0 "AL" \
      "${ICON}"
  elif command -v convert >/dev/null 2>&1; then
    convert -size 256x256 "xc:#1e1e2e" \
      -fill "#cba6f7" -gravity center -pointsize 72 -annotate 0 "AL" \
      "${ICON}"
  else
    echo "Warning: packaging/ascension-logs.png missing and ImageMagick not found" >&2
  fi
fi
if [[ -f "${ICON}" ]]; then
  cp "${ICON}" "${APPDIR}/ascension-logs.png"
fi

export ARCH=x86_64
export VERSION
export APPIMAGE_EXTRACT_AND_RUN=1
"${APPIMAGETOOL}" "${APPDIR}" "${OUTPUT}"
echo "Wrote ${OUTPUT}"
