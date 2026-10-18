# Agent harness: build ONE native test target and run ONE ctest suite, in a visible window that closes itself when
# done. For the tight loop on a single suite (the full chain stays the gate). The marker is written in finally, so a
# watcher is told the run ended however it ended. Everything stays on D:.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\native-one-suite-watched.ps1 -Target modification_tests -Suite unit_modification
param([string]$Target = 'modification_tests', [string]$Suite = 'unit_modification', [string]$Preset = 'windows-x64-release')
$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4'
$N4 = Join-Path $Root 'nexa4d'
$DK = Join-Path $Root 'only_for_testing\future_testing\tools\w64devkit\bin'
$Tmp = Join-Path $N4 'builds\tmp'
$Dir = Join-Path $N4 'third_party\ai_agent_debugging\logs\build'
New-Item -ItemType Directory -Force -Path $Tmp, $Dir | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = Join-Path $Dir "one-suite-$Suite-$stamp.log"
$Mark = Join-Path $Dir 'one-suite.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = "NEXA build $Target and run $Suite (agent)"
$env:PATH = "$DK;$env:PATH"; $env:TMP = $Tmp; $env:TEMP = $Tmp
$env:CMAKE_BUILD_PARALLEL_LEVEL = '4'
$exit = -1
try {
  Set-Location $N4
  Add-Content -LiteralPath $Log -Encoding utf8 -Value "build $Target, run $Suite ($stamp)"
  & "$DK\cmake.exe" --build --preset $Preset --target $Target 2>&1 | ForEach-Object { "$_" } | Add-Content -LiteralPath $Log -Encoding utf8
  $exit = $LASTEXITCODE
  if ($exit -ne 0) { Add-Content -LiteralPath $Log -Encoding utf8 -Value "BUILD FAILED exit=$exit" }
  else {
    & "$DK\ctest.exe" --preset $Preset -R "^$Suite`$" 2>&1 | ForEach-Object { "$_" } | Add-Content -LiteralPath $Log -Encoding utf8
    $exit = $LASTEXITCODE
    Add-Content -LiteralPath $Log -Encoding utf8 -Value $(if ($exit -eq 0) { "SUITE PASSED $Suite" } else { "SUITE FAILED $Suite exit=$exit" })
  }
} finally {
  Set-Content -LiteralPath $Mark -Value "exit=$exit log=$Log" -Encoding utf8
}
