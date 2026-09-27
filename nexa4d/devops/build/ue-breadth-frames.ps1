# Phase 9 frame performance: run the real renderer against every world the breadth proof synthesised.
# Each run loads one synthesised world, takes measured evidence frames, then generates 5,000 further parts in the
# background while frame times are recorded. Same capture path as Phase 3, one run per category.
# Drive boundary: DDC, Zen, UBT and TMP stay under nexa4d/builds/ue on D:.
param(
  [string]$Root = 'D:\personal project\NEXA-4\nexa4d',
  [string]$WorldDir = 'D:\personal project\NEXA-4\nexa4d\builds\windows-x64\release\breadth-worlds',
  [string]$UE = 'E:\dekstop application\software\UE_5.8'
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$proj = Join-Path $Root 'frontend\studio\NexaStudio.uproject'
$out = Join-Path $Root 'builds\ue'
$logs = Join-Path $Root 'logs\app'
$base = Join-Path $out 'breadth'
foreach ($d in @($out, "$out\DDC", "$out\Zen\Data", "$out\tmp", "$out\UBT", $logs, $base)) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$out\tmp"; $env:TEMP = "$out\tmp"; $env:UBT_WORKING_DIR = "$out\UBT"

$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$report = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); world_dir = $WorldDir; runs = @() }
$worlds = Get-ChildItem -LiteralPath $WorldDir -Filter 'breadth-*.json' | Sort-Object Name
if (-not $worlds) { "no synthesised worlds found in $WorldDir"; exit 1 }

foreach ($world in $worlds) {
  $category = $world.BaseName -replace '^breadth-', ''
  $captureDir = Join-Path $base $category
  New-Item -ItemType Directory -Force -Path $captureDir | Out-Null
  "frames: $category"
  & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$proj" -game -windowed -resx=1280 -resy=720 -nosplash `
      -NexaWorld="$($world.FullName)" -NexaCapture="$captureDir" -abslog="$logs\breadth-$category-$stamp.log" | Out-Null
  $exit = $LASTEXITCODE
  $reportPath = Join-Path $captureDir 'capture-report.json'
  $row = [ordered]@{ category = $category; world = $world.FullName; exit = $exit }
  if (Test-Path $reportPath) {
    $cap = Get-Content -LiteralPath $reportPath -Raw | ConvertFrom-Json
    $row.frames_measured = $cap.frames_measured
    $row.frame_ms_p50 = $cap.frame_ms_p50
    $row.frame_ms_p95 = $cap.frame_ms_p95
    $row.frame_ms_max = $cap.frame_ms_max
    $row.subsystem_tick_ms_max = $cap.subsystem_tick_ms_max
    $row.entities_at_end = $cap.entities_at_end
    $row.actors_at_end = $cap.actors_at_end
    $row.coarse_at_end = $cap.coarse_at_end
    $row.load_error = $cap.load_error
    $row.shots = $cap.shots
  } else {
    $row.capture_report = 'MISSING'
  }
  $report.runs += $row
  "  p95=$($row.frame_ms_p95) ms max=$($row.frame_ms_max) ms entities=$($row.entities_at_end) actors=$($row.actors_at_end)"
}

$path = Join-Path $Root "docs\results\PHASE9-FRAMES-$stamp.json"
[System.IO.File]::WriteAllText($path, (($report | ConvertTo-Json -Depth 8) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"results -> $path"
$free = (Get-PSDrive D).Free / 1GB
"D_free_GB: $([math]::Round($free, 2))"
