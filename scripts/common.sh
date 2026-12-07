# Shared settings for the scripts. Override with environment variables or a local .env file.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
[[ -f "$ROOT/.env" ]] && source "$ROOT/.env"
WII_IP="${WII_IP:-192.168.0.8}"
WII_PORT="${WII_PORT:-4299}"
BUILD_IMAGE="${BUILD_IMAGE:-tres-princesas-build}"
PY="$ROOT/tools/.venv/bin/python"; [[ -x "$PY" ]] || PY="$(command -v python3)"  # venv from scripts/setup.sh; plain python3 is enough for levels
export DOCKER_DEFAULT_PLATFORM=linux/amd64
DOL="$ROOT/game/tres-princesas.dol"

in_docker() {  # run a command inside the devkitPPC build image with the project mounted
  docker run --rm -v "$ROOT:/project" -w /project "$BUILD_IMAGE" bash -c "$*"
}
