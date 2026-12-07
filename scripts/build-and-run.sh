#!/usr/bin/env bash
# Build, then send to the Wii. Extra args go to the build (e.g. DEBUG=1).
set -euo pipefail
DIR="$(dirname "$0")"
"$DIR/build.sh" "$@"
"$DIR/deploy.sh"
