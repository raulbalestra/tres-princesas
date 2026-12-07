#!/usr/bin/env bash
# Uploads dist/apps/tres-princesas to the SD card through an FTP server running on the Wii
# (e.g. FTPii). Only touches sd:/apps/tres-princesas. Usage: scripts/ftp-upload.sh
set -euo pipefail
source "$(dirname "$0")/common.sh"
cd "$ROOT"
[[ -d dist/apps/tres-princesas ]] || scripts/package.sh
for f in boot.dol icon.png meta.xml; do
  curl --ftp-create-dirs -T "dist/apps/tres-princesas/$f" "ftp://$WII_IP/apps/tres-princesas/$f" --user "${FTP_USER:-anonymous}:${FTP_PASS:-}"
  echo "[ftp] $f"
done
