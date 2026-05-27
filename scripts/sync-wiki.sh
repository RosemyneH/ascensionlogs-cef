#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WIKI_SRC="${ROOT}/wiki"
WIKI_REPO="${WIKI_REPO:-https://github.com/RosemyneH/ascensionlogs-cef.wiki.git}"

if [[ ! -d "${WIKI_SRC}" ]]; then
  echo "Missing wiki source: ${WIKI_SRC}" >&2
  exit 1
fi

TMP="$(mktemp -d)"
trap 'rm -rf "${TMP}"' EXIT

echo "Cloning wiki repo..."
if ! git clone "${WIKI_REPO}" "${TMP}/wiki" 2>/dev/null; then
  cat >&2 <<'EOF'
Could not clone the wiki repository.

1. On GitHub: repo Settings → General → Features → enable Wikis
2. Open the Wiki tab and create any page (initializes the wiki git repo)
3. Run this script again

Override the clone URL with WIKI_REPO if needed.
EOF
  exit 1
fi

cp "${WIKI_SRC}"/*.md "${TMP}/wiki/"
cd "${TMP}/wiki"

git add -A
if git diff --staged --quiet; then
  echo "Wiki already up to date."
  exit 0
fi

git commit -m "Sync wiki from ascensionlogs-cef main repo"
git push
echo "Wiki published."
