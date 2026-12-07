#!/usr/bin/env bash
# Builds game/tres-princesas.dol inside Docker. Usage: scripts/build.sh [DEBUG=1] [NETLOG_HOST=ip] [clean]
set -euo pipefail
source "$(dirname "$0")/common.sh"
cd "$ROOT"
# levels are cheap to convert and must match the source text: always refresh
"$PY" tools/build_levels.py >/dev/null
REV="$(date +%Y%m%d-%H%M)"
in_docker "make -C game -j${JOBS:-4} GIT_REV=$REV $*"
ls -la "$DOL" | awk '{print "[build] " $NF ": " $5 " bytes"}'
