# Host tests + ESPHome config/compile checks in Docker. The checkout is mounted read-only,
# the toolchains live in the named volume $CacheVolume, so the second run is fast.
# Usage: docker\check.ps1 [host] [config] [esp32] [bk72xx]   (default: all parts)
param(
  [Parameter(Position = 0, ValueFromRemainingArguments = $true)][ValidateSet('host', 'config', 'esp32', 'bk72xx')][string[]]$Parts = @('host', 'config', 'esp32', 'bk72xx'),
  [string]$EsphomeImage = 'ghcr.io/esphome/esphome:2026.12.0',
  [string]$CacheVolume = 'esphome-cache'
)
$ErrorActionPreference = 'Stop'
docker info *> $null
if ($LASTEXITCODE -ne 0) { Write-Error 'Docker is not running. Start Docker Desktop and run this again.'; exit 1 }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path

foreach ($part in $Parts) {
  Write-Host "== $part" -ForegroundColor Cyan
  if ($part -eq 'host') {
    docker run --rm -v "${root}:/src:ro" gcc:14 sh /src/docker/run-host-tests.sh
  } else {
    docker run --rm -v "${root}:/src:ro" -v "${CacheVolume}:/cache" --entrypoint sh $EsphomeImage /src/docker/run-esphome-checks.sh $part
  }
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
