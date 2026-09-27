# Phase 3: build the Unreal projection adapter with UBT, run its automation tests headless, run two visual capture
# passes (second one reloads the first's autosave to prove state survives a process restart), write the gate JSON.
# Drive boundary: DDC/Zen/UBT/TMP and both UBT trace paths are pinned under nexa4d/builds/ue (D:).
param([switch]$SkipBuild, [switch]$SkipCapture)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4'; $N4 = Join-Path $Root 'nexa4d'
$UE = 'E:\dekstop application\software\UE_5.8'
$Proj = Join-Path $N4 'frontend\studio\NexaStudio.uproject'
$Out = Join-Path $N4 'builds\ue'; $Logs = Join-Path $N4 'logs\build'; $AppLogs = Join-Path $N4 'logs\app'; $Reports = Join-Path $Out 'automation'; $Cap1 = Join-Path $Out 'capture-1'; $Cap2 = Join-Path $Out 'capture-2'; $Uba = Join-Path $Out 'UBA'; $Profile = Join-Path $Out 'profile'
foreach ($d in @($Out, $Logs, $AppLogs, "$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\UBT", $Uba, "$Profile\LocalAppData", "$Profile\AppData", $Logs, $Reports)) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'; $env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"; $env:UBT_WORKING_DIR = "$Out\UBT"
$env:LOCALAPPDATA = "$Profile\LocalAppData"; $env:APPDATA = "$Profile\AppData"
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); steps = [ordered]@{} }

if (-not $SkipBuild) {
  "build: UBT NexaStudioEditor Win64 Development"
  # UBT derives its installed-engine writable directory from LOCALAPPDATA; the process-scoped D: profile above
  # redirects its unconditional Trace.uba. Explicit switches cover the normal log and UBA executor trace.
  & "$UE\Engine\Build\BatchFiles\Build.bat" NexaStudioEditor Win64 Development -Project="$Proj" -WaitMutex -NoHotReload -Log="$Logs\ubt-$stamp.log" -UBATraceOutputFile="$Uba\Trace-$stamp.uba" 2>&1 | Tee-Object -FilePath "$Logs\build-$stamp.log" | Select-Object -Last 25
  $R.steps.build_exit = $LASTEXITCODE
  if ($LASTEXITCODE -ne 0) { "BUILD FAILED exit=$LASTEXITCODE (log $Logs\build-$stamp.log)"; exit $LASTEXITCODE }
}

"tests: headless automation NexaStudio.*"
Get-ChildItem $Reports -File -ErrorAction SilentlyContinue | Remove-Item -Force
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Proj" -ExecCmds="Automation RunTests NexaStudio; Quit" -unattended -nosplash -nullrhi -nop4 -ReportExportPath="$Reports" -abslog="$Logs\tests-$stamp.log" | Out-Null
$R.steps.tests_exit = $LASTEXITCODE
$idx = Join-Path $Reports 'index.json'
if (Test-Path $idx) {
  $rep = Get-Content -LiteralPath $idx -Raw | ConvertFrom-Json
  $R.steps.tests = [ordered]@{ succeeded = $rep.succeeded; failed = $rep.failed; not_run = $rep.notRun; total = $rep.totalTests; report = $idx }
  "tests: succeeded=$($rep.succeeded) failed=$($rep.failed) total=$($rep.totalTests)"
  foreach ($t in $rep.tests) { $st = $t.state; "  [$st] $($t.fullTestPath)"; if ($st -ne 'Success') { foreach ($e in $t.entries) { if ($e.event.type -eq 'Error') { "      ERROR: $($e.event.message)" } } } }
} else { "tests: no report produced (see $Logs\tests-$stamp.log)"; $R.steps.tests = 'NO_REPORT' }

if (-not $SkipCapture) {
  foreach ($d in @($Cap1, $Cap2)) { if (Test-Path $d) { Remove-Item -Recurse -Force $d }; New-Item -ItemType Directory -Force -Path $d | Out-Null }
  "capture 1: -game with screenshots, frame timing during background generation, autosave"
  & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Proj" -game -windowed -resx=1280 -resy=720 -nosplash -NexaCapture="$Cap1" -abslog="$AppLogs\capture1-$stamp.log" | Out-Null
  $R.steps.capture1_exit = $LASTEXITCODE
  "capture 2: restart, reload capture-1 autosave"
  & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Proj" -game -windowed -resx=1280 -resy=720 -nosplash -NexaLoadAutosave="$Cap1\autosave.json" -NexaCapture="$Cap2" -abslog="$AppLogs\capture2-$stamp.log" | Out-Null
  $R.steps.capture2_exit = $LASTEXITCODE
  foreach ($c in @(@('capture1', $Cap1), @('capture2', $Cap2))) {
    $rp = Join-Path $c[1] 'capture-report.json'
    if (Test-Path $rp) { $R.steps[$c[0]] = Get-Content -LiteralPath $rp -Raw | ConvertFrom-Json; "$($c[0]): frames=$($R.steps[$c[0]].frames_measured) p95=$($R.steps[$c[0]].frame_ms_p95) ms max=$($R.steps[$c[0]].frame_ms_max) ms entities=$($R.steps[$c[0]].entities_at_end) hash_end=$($R.steps[$c[0]].hash_at_end)" } else { $R.steps[$c[0]] = 'NO_REPORT' }
    $R.steps["$($c[0])_screenshots"] = @(Get-ChildItem $c[1] -Filter *.png -ErrorAction SilentlyContinue | ForEach-Object { [ordered]@{ file = $_.Name; bytes = $_.Length } })
  }
}
$outJson = Join-Path $N4 "docs\results\PHASE3-UE-RUN-$stamp.json"
[System.IO.File]::WriteAllText($outJson, (($R | ConvertTo-Json -Depth 8) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"results -> $outJson"
"D_free_GB: $([math]::Round((Get-PSDrive D).Free/1GB,2))"
