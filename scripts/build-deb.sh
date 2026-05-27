#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="${1:-0.0.0}"
VERSION="${VERSION#v}"
RELEASE="${ROOT}/build/Release"
PKGROOT="${ROOT}/build/pkgroot"
OUTPUT="${ROOT}/ascensionlogs_${VERSION}_amd64.deb"

if [[ ! -x "${RELEASE}/AscensionLogs" ]]; then
  echo "Build the app first: cmake --build build" >&2
  exit 1
fi

bash "${ROOT}/scripts/ensure-packaging-icon.sh"

if [[ -z "${NFPM:-}" ]]; then
  if command -v nfpm >/dev/null 2>&1; then
    NFPM=nfpm
  else
    NFPM="${ROOT}/build/nfpm"
    if [[ ! -x "${NFPM}" ]]; then
      echo "Downloading nfpm…" >&2
      mkdir -p "${ROOT}/build"
      curl -fsSL -o "${ROOT}/build/nfpm.tgz" \
        "https://github.com/goreleaser/nfpm/releases/download/v2.46.3/nfpm_2.46.3_Linux_x86_64.tar.gz"
      tar -xzf "${ROOT}/build/nfpm.tgz" -C "${ROOT}/build" nfpm
      chmod +x "${NFPM}"
    fi
  fi
fi

rm -rf "${PKGROOT}"
mkdir -p "${PKGROOT}/opt/ascensionlogs"
cp -a "${RELEASE}/." "${PKGROOT}/opt/ascensionlogs/"
chmod +x "${PKGROOT}/opt/ascensionlogs/AscensionLogs"

mkdir -p "${PKGROOT}/usr/bin"
cat > "${PKGROOT}/usr/bin/ascensionlogs" <<'EOF'
#!/bin/sh
exec /opt/ascensionlogs/AscensionLogs "$@"
EOF
chmod +x "${PKGROOT}/usr/bin/ascensionlogs"

export NFPM_VERSION="${VERSION}"
cd "${ROOT}"
rm -f ascensionlogs_*_amd64.deb
"${NFPM}" pkg --packager deb --config packaging/nfpm.yaml --target .

if [[ -f "${OUTPUT}" ]]; then
  echo "Wrote ${OUTPUT}"
else
  DEB="$(ls -1 ascensionlogs_*_amd64.deb 2>/dev/null | head -1)"
  echo "Wrote ${DEB}"
fi
