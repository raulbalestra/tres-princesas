#!/usr/bin/env bash
# Builds the gameplay code for the host with AddressSanitizer/UBSan and runs the bot simulation.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
S="$ROOT/game/source"
mkdir -p "$ROOT/build"
PY="$ROOT/tools/.venv/bin/python"; [[ -x "$PY" ]] || PY="$(command -v python3)"
"$PY" "$ROOT/tools/build_levels.py" >/dev/null
# every collectable, checkpoint and portal must be reachable by a plain jump (no powers)
"$PY" "$ROOT/tools/level_reach.py" $(cd "$ROOT/assets/levels" && ls *.txt | sed 's/\.txt$//')
clang -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -DGAME_DEBUG=0 -DGAME_REV=\"host\" \
  -I"$ROOT/tests/stubs" -I"$S" -I"$S/gen" -I"$S/core" -I"$S/render" -I"$S/audio" -I"$S/game" -I"$S/scenes" \
  -Wall -Wno-unused-function \
  "$S/game/player.c" "$S/game/entities.c" "$S/game/boss.c" "$S/game/level.c" "$S/game/world.c" \
  "$S/render/particles.c" "$ROOT/tests/stubs/host_stubs.c" "$ROOT/tests/sim.c" -lm -o "$ROOT/build/sim"
"$ROOT/build/sim"
