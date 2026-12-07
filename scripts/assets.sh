#!/usr/bin/env bash
# Regenerates all game assets (characters, art, audio, levels). Character cut-outs are cached.
set -euo pipefail
source "$(dirname "$0")/common.sh"
cd "$ROOT"
"$PY" tools/build_characters.py
"$PY" tools/build_art.py
"$PY" tools/build_audio.py
"$PY" tools/build_levels.py
