#!/usr/bin/env bash
# Builds the local build image "tres-princesas-build" (devkitppc + GRRLIB) and the Python asset venv.
# Idempotent: safe to run again. Does not reinstall Docker/Colima/devkitPro.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE="${BUILD_IMAGE:-tres-princesas-build}"
export DOCKER_DEFAULT_PLATFORM=linux/amd64
cd "$ROOT"

if [[ "${1:-}" != "--force" ]] && docker image inspect "$IMAGE" >/dev/null 2>&1; then
  echo "[setup] image $IMAGE already exists (use --force to rebuild)"
else
  echo "[setup] building $IMAGE"
  if ! docker build -t "$IMAGE" . ; then
    # Fallback for Colima + legacy builder "failed to export image" bug: same steps via run+commit.
    echo "[setup] docker build failed, using run+commit fallback"
    docker rm -f tp-setup >/dev/null 2>&1 || true
    docker run --name tp-setup -v "$ROOT/vendor/GRRLIB:/src/GRRLIB:ro" devkitpro/devkitppc:latest \
      bash -c 'cp -r /src/GRRLIB /tmp/GRRLIB && cd /tmp/GRRLIB/GRRLIB && make PLATFORM=wii clean all install && rm -rf /tmp/GRRLIB'
    docker commit --change 'WORKDIR /project' tp-setup "$IMAGE"
    docker rm tp-setup >/dev/null
  fi
fi

if [[ ! -x tools/.venv/bin/python ]]; then
  echo "[setup] creating Python venv for asset tools"
  # rembg/onnxruntime have no wheels for very new Pythons: prefer 3.13/3.12/3.11.
  PY="${PYTHON:-$(command -v python3.13 || command -v python3.12 || command -v python3.11 || command -v python3)}"
  "$PY" -m venv tools/.venv
fi
tools/.venv/bin/pip install -q -r tools/requirements.txt
echo "[setup] done"
