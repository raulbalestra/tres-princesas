#!/usr/bin/env bash
# Sends the DOL to the Homebrew Channel over the network (Wiiload HAXX 0.5, zlib).
# Usage: scripts/deploy.sh [file.dol]   (WII_IP / WII_PORT override the target)
set -euo pipefail
source "$(dirname "$0")/common.sh"
FILE="${1:-$DOL}"
[[ -f "$FILE" ]] || { echo "[deploy] $FILE not found - run scripts/build.sh"; exit 1; }
python3 "$ROOT/tools/wiiload.py" --host "$WII_IP" --port "$WII_PORT" "$FILE"
