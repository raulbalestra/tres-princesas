#!/usr/bin/env bash
# Creates the Homebrew Channel package: dist/apps/tres-princesas/{boot.dol,icon.png,meta.xml} + zip.
# Copy dist/apps to the SD root, or use scripts/ftp-upload.sh.
set -euo pipefail
source "$(dirname "$0")/common.sh"
cd "$ROOT"
[[ -f "$DOL" ]] || scripts/build.sh
OUT="dist/apps/tres-princesas"
rm -rf dist && mkdir -p "$OUT"
cp "$DOL" "$OUT/boot.dol"
"$PY" tools/make_icon.py "$OUT/icon.png"
sed -e "s/@VERSION@/0.1-$(date +%Y%m%d)/" -e "s/@DATE@/$(date +%Y%m%d%H%M%S)/" packaging/meta.xml > "$OUT/meta.xml"
# The Homebrew Channel installs a zip received over Wiiload into sd:/apps/ and requires the app folder
# at the zip root (tres-princesas/boot.dol), not apps/tres-princesas/ (see hbc manage_check_zip_app).
rm -f dist/tres-princesas-hbc.zip
(cd dist/apps && zip -qrD ../tres-princesas-hbc.zip tres-princesas)
echo "[package] dist/tres-princesas-hbc.zip"
find dist -type f | sed 's/^/  /'
