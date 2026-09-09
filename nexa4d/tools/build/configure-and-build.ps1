# nexa4d configure + build + test, D: only.
# Toolchain: repo-resident w64devkit FIRST on PATH. Compiler/CMake temporaries -> builds/tmp (git-ignored).
param([string]$Preset = 'windows-x64-release', [switch]$NoTest)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4'
$N4   = Join-Path $Root 'nexa4d'
$DK   = Join-Path $Root 'only_for_testing\future_testing\tools\w64devkit\bin'
$Tmp  = Join-Path $N4 'builds\tmp'
New-Item -ItemType Directory -Force -Path $Tmp | Out-Null
$env:PATH = "$DK;$env:PATH"; $env:TMP = $Tmp; $env:TEMP = $Tmp
Set-Location $N4
"toolchain: " + ((& "$DK\g++.exe" --version | Select-Object -First 1)) + " | " + ((& "$DK\cmake.exe" --version | Select-Object -First 1)) + " | ninja " + (& "$DK\ninja.exe" --version)
& "$DK\cmake.exe" --preset $Preset
if ($LASTEXITCODE -ne 0) { "CONFIGURE FAILED exit=$LASTEXITCODE"; exit $LASTEXITCODE }
& "$DK\cmake.exe" --build --preset $Preset
if ($LASTEXITCODE -ne 0) { "BUILD FAILED exit=$LASTEXITCODE"; exit $LASTEXITCODE }
if (-not $NoTest) {
  & "$DK\ctest.exe" --preset $Preset
  if ($LASTEXITCODE -ne 0) { "TESTS FAILED exit=$LASTEXITCODE"; exit $LASTEXITCODE }
}
"OK preset=$Preset"
exit 0
