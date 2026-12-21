#!/bin/sh
# Same as check.ps1 for Linux/macOS/Git Bash.
# Usage: docker/check.sh [host] [config] [esp32] [bk72xx]   (default: all parts)
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
IMAGE=${ESPHOME_IMAGE:-ghcr.io/esphome/esphome:2026.12.0}
VOLUME=${CACHE_VOLUME:-esphome-cache}
[ $# -gt 0 ] || set -- host config esp32 bk72xx
for part in "$@"; do
  case "$part" in host|config|esp32|bk72xx) ;; *) echo "Unknown part: $part (host, config, esp32, bk72xx)" >&2; exit 2 ;; esac
done
docker info >/dev/null 2>&1 || { echo "Docker is not running. Start Docker Desktop and run this again." >&2; exit 1; }
export MSYS_NO_PATHCONV=1
for part in "$@"; do
  echo "== $part"
  if [ "$part" = host ]; then
    docker run --rm -v "$ROOT:/src:ro" gcc:14 sh /src/docker/run-host-tests.sh
  else
    docker run --rm -v "$ROOT:/src:ro" -v "$VOLUME:/cache" --entrypoint sh "$IMAGE" /src/docker/run-esphome-checks.sh "$part"
  fi
done
