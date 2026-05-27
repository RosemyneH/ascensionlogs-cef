#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="${1:-0.0.0}"
ARTIFACT="${2:-AscensionLogs-linux64}"

cd "${ROOT}"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DAPP_VERSION="${VERSION#v}"
cmake --build build -j"$(nproc)"

(cd build/Release && tar czf "../../${ARTIFACT}.tar.gz" .)
bash scripts/build-appimage.sh "${VERSION}"
bash scripts/build-deb.sh "${VERSION}"

echo "Linux release artifacts:"
ls -lh "${ARTIFACT}.tar.gz" AscensionLogs-x86_64.AppImage ascensionlogs_*_amd64.deb
