#!/usr/bin/env bash
# Builds and runs the SDL version on the Mac (needs: brew install sdl2 cmake). Usage: scripts/build-mac.sh [norun]
set -euo pipefail
source "$(dirname "$0")/common.sh"
cd "$ROOT"
"$PY" tools/build_levels.py >/dev/null
cmake -S platform/sdl -B build/sdl-mac -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build/sdl-mac -j4
[[ "${1:-}" == norun ]] || ./build/sdl-mac/tres-princesas
