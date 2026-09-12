# Runs the steps that depend on a finished benchmark, in order, in a window a person can watch - and writes a marker
# file when it is done so nobody has to poll or be asked.
#
#   0. wait until the bench's output file has the expected number of "results so far" lines and no llama-server runs
#   1. native build (the CLI the bench uses cannot be rebuilt while the bench holds it) and every native test
#   2. Unreal editor target, then the in-engine automation suite
#   3. the prompts whose logs say "ran out of room" are run again on the rebuilt binary, per model
#   4. marker written, banner shown, three beeps
#
# Everything it writes is under builds/ on D:. It never stops or starts anything that is not NEXA's own.
param(
  [string]$Root = 'D:\personal project\NEXA-4\nexa4d',
  [string]$UE = 'E:\dekstop application\software\UE_5.8',
  [string]$BenchOut = 'builds\logs\bench-full-3.out',
  [int]$ExpectedResultLines = 2,
  [string]$Marker = 'builds\logs\after-bench-3.done',
  [string]$ChainLog = 'builds\logs\after-bench-3.log',
  [string]$KeepLogsIn = 'builds\logs\bench-3',
  [switch]$SkipRerun
)
$ErrorActionPreference = 'Continue'
$host.UI.RawUI.WindowTitle = 'NEXA after-bench chain'
$log = Join-Path $Root $ChainLog
$marker = Join-Path $Root $Marker
$benchOut = Join-Path $Root $BenchOut
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
function Finish([string]$status, [string]$summary) {
  Log "STAGE END: $status - $summary"
  Set-Content -LiteralPath $marker -Value "$status | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') | $summary" -Encoding utf8
  foreach ($i in 1..3) { [console]::beep(880, 300); Start-Sleep -Milliseconds 200 }
  Write-Host ''; Write-Host "==== CHAIN $status ====" -ForegroundColor $(if ($status -eq 'DONE') { 'Green' } else { 'Red' }); Write-Host $summary
}
$summary = @()

# ---- 0. wait for the bench
Log "STAGE 0: waiting for the bench ($BenchOut) to finish: $ExpectedResultLines 'results so far' lines and no llama-server"
while ($true) {
  $n = 0
  if (Test-Path -LiteralPath $benchOut) { $n = @(Select-String -LiteralPath $benchOut -Pattern 'results so far' -ErrorAction SilentlyContinue).Count }
  $srv = Get-Process -Name 'llama-server' -ErrorAction SilentlyContinue
  if ($n -ge $ExpectedResultLines -and -not $srv) { break }
  Start-Sleep -Seconds 20
}
Log 'bench finished'
$keep = Join-Path $Root $KeepLogsIn
New-Item -ItemType Directory -Force -Path $keep | Out-Null
Get-ChildItem -LiteralPath (Join-Path $Root 'builds\logs') -Filter 'bench-*.log' | Copy-Item -Destination $keep -Force
Copy-Item -LiteralPath $benchOut -Destination $keep -Force
$benchRows = Get-Content -LiteralPath $benchOut | Where-Object { $_ -match '^\s+(3b|7b) ' }
foreach ($r in $benchRows) { Log ("bench: " + $r.Trim()) }
$summary += "bench rows: $(@($benchRows).Count)"

# ---- 1. native build and tests
Log 'STAGE 1: native build (room fixes) and ctest'
$env:PATH = 'D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit\bin;' + $env:PATH
$env:TMP = Join-Path $Root 'builds\tmp'; $env:TEMP = $env:TMP; $env:TMPDIR = $env:TMP
$buildOut = Join-Path $Root 'builds\logs\after-bench-build.out'
cmd /c "cmake --build `"$Root\builds\windows-x64\release`" > `"$buildOut`" 2>&1"
$nativeOk = ($LASTEXITCODE -eq 0)
if (-not $nativeOk) {
  Log 'FAIL: native build failed'
  Get-Content -LiteralPath $buildOut | Select-String -Pattern 'error' | Select-Object -First 6 | ForEach-Object { Log ("  " + $_.Line.Trim()) }
  $summary += 'native build FAIL'
} else {
  $ctestOut = Join-Path $Root 'builds\logs\after-bench-ctest.out'
  cmd /c "ctest --test-dir `"$Root\builds\windows-x64\release`" > `"$ctestOut`" 2>&1"
  $ctestLine = (Get-Content -LiteralPath $ctestOut | Select-String -Pattern 'tests passed|tests failed' | Select-Object -First 1).Line
  Log "ctest: $ctestLine"
  $summary += "ctest: $ctestLine"
  if ($ctestLine -notmatch '100% tests passed') { $nativeOk = $false; Log 'FAIL: native tests failed'; Get-Content -LiteralPath $ctestOut | Select-String -Pattern '\*\*\*Failed|Failed' | ForEach-Object { Log ("  " + $_.Line.Trim()) } }
}

# ---- 2. editor target and in-engine suite
Log 'STAGE 2: Unreal editor target (UBT) and the in-engine automation suite'
$ubtOut = Join-Path $Root 'builds\logs\after-bench-ubt.out'
& "$UE\Engine\Build\BatchFiles\Build.bat" NexaStudioEditor Win64 Development "-Project=$Root\apps\studio\NexaStudio.uproject" -WaitMutex | Out-File -LiteralPath $ubtOut -Encoding utf8
$ubtOk = ($LASTEXITCODE -eq 0)
Log "UBT: $(if ($ubtOk) { 'Succeeded' } else { 'FAILED' })"
$summary += "UBT: $(if ($ubtOk) { 'ok' } else { 'FAIL' })"
if (-not $ubtOk) { Get-Content -LiteralPath $ubtOut | Select-String -Pattern 'error' | Select-Object -First 6 | ForEach-Object { Log ("  " + $_.Line.Trim()) } }
if ($ubtOk) {
  & powershell -NoProfile -ExecutionPolicy Bypass -File "$Root\tools\build\ue-build-and-test.ps1" -SkipBuild -SkipCapture | Out-File -LiteralPath (Join-Path $Root 'builds\logs\after-bench-automation.out') -Encoding utf8
  try {
    $idx = Get-Content -LiteralPath "$Root\builds\ue\automation\index.json" -Raw -Encoding UTF8 | ConvertFrom-Json
    Log "automation: succeeded=$($idx.succeeded) failed=$($idx.failed) notrun=$($idx.notRun)"
    $summary += "automation: $($idx.succeeded) ok / $($idx.failed) failed"
    if ($idx.failed -gt 0) { Log 'FAIL: in-engine tests failed' }
  } catch { Log "FAIL: could not read the automation index: $_"; $summary += 'automation: unreadable' }
}

# ---- 3. the cut-off prompts again, on the rebuilt binary
if ($SkipRerun) { Log 'STAGE 3: skipped by request' }
elseif (-not $nativeOk) { Log 'STAGE 3: skipped - the native build or its tests failed, so there is no binary worth measuring' }
else {
  Log 'STAGE 3: the prompts whose answers ran out of room, again on the rebuilt binary, per model'
  foreach ($tag in @('3b', '7b')) {
    $cut = @(Get-ChildItem -LiteralPath $keep -Filter "bench-$tag-*.log" | Where-Object { Select-String -LiteralPath $_.FullName -Pattern 'ran out of room' -Quiet } | ForEach-Object { $_.BaseName -replace "^bench-$tag-", '' })
    if ($cut.Count -eq 0) { Log "  ${tag}: nothing was cut off"; continue }
    Log "  ${tag}: $($cut -join ', ')"
    & python "$Root\tools\validation\local-model-bench.py" --models $tag --cases ($cut -join ',')
    $newest = Get-ChildItem -LiteralPath (Join-Path $Root 'docs\results') -Filter 'LOCAL-MODEL-BENCH-*.json' | Sort-Object LastWriteTime | Select-Object -Last 1
    Log "  results -> $($newest.Name)"
    $summary += "rerun ${tag}: $($cut -join ',') -> $($newest.Name)"
  }
}

Finish $(if ($nativeOk -and $ubtOk) { 'DONE' } else { 'DONE WITH FAILURES' }) ($summary -join '; ')
