# Host test + ESPHome config/compile checks in Docker. The checkout is mounted read-only,
# the toolchains live in the named volume $CacheVolume, so the second run is fast.
# Usage: docker\check.ps1 [-SkipCompile]
param([switch]$SkipCompile, [string]$EsphomeImage = 'ghcr.io/esphome/esphome:2026.11.1', [string]$CacheVolume = 'esphome-cache')
$ErrorActionPreference = 'Stop'
docker info *> $null
if ($LASTEXITCODE -ne 0) { Write-Error 'Docker is not running. Start Docker Desktop and run this again.'; exit 1 }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$env:MSYS_NO_PATHCONV = '1'

Write-Host '== Host test (gcc)' -ForegroundColor Cyan
docker run --rm -v "${root}:/src:ro" gcc:14 sh /src/docker/run-host-tests.sh
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host '== ESPHome config/compile checks' -ForegroundColor Cyan
docker run --rm -v "${root}:/src:ro" -v "${CacheVolume}:/cache" -e "SKIP_COMPILE=$([int]$SkipCompile.IsPresent)" --entrypoint sh $EsphomeImage /src/docker/run-esphome-checks.sh
exit $LASTEXITCODE
