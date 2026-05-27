#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CEF_DIR="${ROOT}/third_party/cef"
CEF_VERSION="${CEF_VERSION:-148.0.9+g0d9d52a+chromium-148.0.7778.180}"

detect_platform() {
  case "$(uname -s)" in
    Linux)  echo "linux64" ;;
    MINGW*|MSYS*|CYGWIN*) echo "windows64" ;;
    *)
      echo "unsupported platform: $(uname -s)" >&2
      exit 1
      ;;
  esac
}

PLATFORM="$(detect_platform)"
ARCHIVE="cef_binary_${CEF_VERSION}_${PLATFORM}.tar.bz2"
ENCODED_ARCHIVE="$(python3 -c "import urllib.parse,sys; print(urllib.parse.quote(sys.argv[1], safe=''))" "${ARCHIVE}")"
URL="https://cef-builds.spotifycdn.com/${ENCODED_ARCHIVE}"
CACHE="${ROOT}/third_party/${ARCHIVE}"

mkdir -p "${ROOT}/third_party"

if [[ -f "${CEF_DIR}/CMakeLists.txt" ]]; then
  echo "CEF already present at ${CEF_DIR}"
  exit 0
fi

echo "Downloading CEF ${CEF_VERSION} (${PLATFORM})..."
if command -v curl >/dev/null 2>&1; then
  curl -fL --retry 3 -o "${CACHE}" "${URL}"
elif command -v wget >/dev/null 2>&1; then
  wget -O "${CACHE}" "${URL}"
else
  echo "curl or wget required" >&2
  exit 1
fi

echo "Extracting..."
rm -rf "${CEF_DIR}"
mkdir -p "${CEF_DIR}"
tar -xjf "${CACHE}" -C "${CEF_DIR}" --strip-components=1
echo "CEF ready: ${CEF_DIR}"
