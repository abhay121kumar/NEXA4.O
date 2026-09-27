# nexa4d Phase 1 build + single-run test (D:-only).
# - GCC from the repo's own w64devkit (D:), placed FIRST on PATH (an old 32-bit C:\MinGW assembler otherwise breaks the build).
# - Compiler temporaries redirected to nexa4d/builds/history/phase1/tmp (git-ignored) so nothing is written under %TEMP% on C:.
# - Runs the proof suite ONCE; console output is saved to nexa4d/docs/logs/, machine result to nexa4d/docs/.
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root  = 'D:\personal project\NEXA-4'
$N4    = Join-Path $Root 'nexa4d'
$DK    = Join-Path $Root 'only_for_testing\future_testing\tools\w64devkit\bin'
$Build = Join-Path $N4 'builds\history\phase1'   # 2026-09-27: was .build; every generated file now lives under builds/
$Tmp   = Join-Path $Build 'tmp'
$Logs  = Join-Path $N4 'logsuild'   # 2026-09-27: one log folder (the old value was a broken two-line string)
New-Item -ItemType Directory -Force -Path $Build, $Tmp, $Logs | Out-Null

$env:PATH = "$DK;$env:PATH"
$env:TMP  = $Tmp
$env:TEMP = $Tmp

$gpp    = Join-Path $DK 'g++.exe'
$src    = Join-Path $N4 'tests\history\phase1\phase1_representation_tests.cpp'
$hdr    = Join-Path $N4 'tests\history\phase1\include\nexa\world.hpp'
$exe    = Join-Path $Build 'phase1_representation_tests.exe'
$stamp  = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$log    = Join-Path $Logs "phase1-run-$stamp.log"
$result = Join-Path $N4 'docs\PHASE1-REPRESENTATION-RESULT.json'

"compiler: " + ((& $gpp --version | Select-Object -First 1))
"build   : $stamp UTC"
& $gpp -std=c++20 -O1 -Wall -Wextra -Wpedantic -I (Join-Path $N4 'tests\history\phase1\include') -I (Join-Path $N4 'third_party') $src -o $exe
if ($LASTEXITCODE -ne 0) { "BUILD FAILED exit=$LASTEXITCODE"; exit $LASTEXITCODE }
"build   : OK -> $exe"
"header  : sha256 " + (Get-FileHash -Algorithm SHA256 -LiteralPath $hdr).Hash
"tests   : sha256 " + (Get-FileHash -Algorithm SHA256 -LiteralPath $src).Hash

& $exe $hdr $src $result | Tee-Object -FilePath $log
$code = $LASTEXITCODE
"exit    : $code"
"log     : $log"
"result  : $result"
exit $code
