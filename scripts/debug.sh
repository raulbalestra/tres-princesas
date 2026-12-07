#!/usr/bin/env bash
# Debug build (overlay on, UDP log to this Mac), deploy, and listen to the log.
set -euo pipefail
source "$(dirname "$0")/common.sh"
HOST_IP="${NETLOG_HOST:-$(ipconfig getifaddr en0 2>/dev/null || ipconfig getifaddr en1 2>/dev/null || echo 0.0.0.0)}"
echo "[debug] netlog host: $HOST_IP"
"$ROOT/scripts/build.sh" DEBUG=1 NETLOG_HOST="$HOST_IP"
"$ROOT/scripts/deploy.sh"
exec python3 "$ROOT/tools/netlog.py" --out "$ROOT/build/netlog.txt"
