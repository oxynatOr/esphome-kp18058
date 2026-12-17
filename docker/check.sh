#!/bin/sh
# Same as check.ps1 for Linux/macOS/Git Bash. SKIP_COMPILE=1 skips the compile step.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
IMAGE=${ESPHOME_IMAGE:-ghcr.io/esphome/esphome:2026.12.0}
VOLUME=${CACHE_VOLUME:-esphome-cache}
docker info >/dev/null 2>&1 || { echo "Docker is not running. Start Docker Desktop and run this again." >&2; exit 1; }
export MSYS_NO_PATHCONV=1
echo "== Host test (gcc)"
docker run --rm -v "$ROOT:/src:ro" gcc:14 sh /src/docker/run-host-tests.sh
echo "== ESPHome config/compile checks"
docker run --rm -v "$ROOT:/src:ro" -v "$VOLUME:/cache" -e "SKIP_COMPILE=${SKIP_COMPILE:-0}" --entrypoint sh "$IMAGE" /src/docker/run-esphome-checks.sh
