# Agent harness: build ONE native test target and run ONE ctest suite, in a visible window that closes itself, logging
# under third_party\ai_agent_debugging\logs\build only, with the marker written in finally (recreated 2026-10-19 after
# the earlier copy went missing from disk; same interface).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\native-one-suite-watched.ps1 -Target modification_tests -Suite unit_modification
param([string]$Target = 'modification_tests', [string]$Suite = 'unit_modification', [string]$Preset = 'windows-x64-release')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$DK = 'D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit\bin'
$LogDir = "$Root\third_party\ai_agent_debugging\logs\build"
New-Item -ItemType Directory -Force -Path $LogDir, "$Root\builds\ue\tmp" | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log  = "$LogDir\one-suite-$Suite-$stamp.log"
$Mark = "$LogDir\one-suite.done"
$host.UI.RawUI.WindowTitle = "NEXA one suite: $Suite"
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$env:PATH = "$DK;" + $env:PATH
$env:CMAKE_BUILD_PARALLEL_LEVEL = '6'
$env:TMP = "$Root\builds\ue\tmp"; $env:TEMP = $env:TMP
$code = -1
try {
  Set-Content -LiteralPath $Log -Value "one suite $Suite (target $Target) $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
  Set-Location -LiteralPath $Root
  & "$DK\cmake.exe" --preset $Preset 2>&1 | Add-Content -LiteralPath $Log -Encoding utf8
  & "$DK\cmake.exe" --build --preset $Preset --target $Target 2>&1 | Add-Content -LiteralPath $Log -Encoding utf8
  $build = $LASTEXITCODE
  if ($build -ne 0) { Add-Content -LiteralPath $Log -Value "BUILD FAILED exit=$build" -Encoding utf8; $code = $build }
  else {
    & "$DK\ctest.exe" --preset $Preset -R "^$Suite`$" 2>&1 | Add-Content -LiteralPath $Log -Encoding utf8
    $code = $LASTEXITCODE
    Add-Content -LiteralPath $Log -Value ($(if ($code -eq 0) { "SUITE PASSED $Suite" } else { "SUITE FAILED $Suite exit=$code" })) -Encoding utf8
  }
} catch {
  Add-Content -LiteralPath $Log -Value "HARNESS ERROR: $_" -Encoding utf8
} finally {
  Set-Content -LiteralPath $Mark -Value "exit=$code log=$Log" -Encoding utf8
}
