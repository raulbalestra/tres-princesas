#!/usr/bin/env bash
# Installs the game permanently on the Wii's SD card WITHOUT removing the card and without an FTP app:
# the Homebrew Channel accepts a .zip over Wiiload and extracts it to sd:/apps/ (it asks for confirmation
# on the TV). The zip contains only apps/tres-princesas/{boot.dol,icon.png,meta.xml}.
# Usage: scripts/install-sd.sh   (Wii must be on the Homebrew Channel main screen)
set -euo pipefail
source "$(dirname "$0")/common.sh"
cd "$ROOT"
scripts/package.sh
scripts/deploy.sh dist/tres-princesas-hbc.zip
echo "[install] zip sent - confirm the installation on the TV if the Homebrew Channel asks."
