# Agent harness: build SEVERAL native targets and run the ctest suites matching a regex, in a visible window that closes
# itself, logging under third_party\ai_agent_debugging\logs\build only, with the marker written in finally (2026-10-19).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\native-targets-watched.ps1 -Targets "nexa,asking_tests" -Suites "^unit_asking$"
# -Parallel: compiles at a time. Two is this 16 GB machine's limit (mistake 42, 2026-10-27: three paged); it was 6 here.
param([string]$Targets = 'nexa', [string]$Suites = '', [string]$Preset = 'windows-x64-release', [int]$Parallel = 2)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$DK = 'D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit\bin'
$LogDir = "$Root\third_party\ai_agent_debugging\logs\build"
New-Item -ItemType Directory -Force -Path $LogDir, "$Root\builds\ue\tmp" | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log  = "$LogDir\targets-$stamp.log"
$Mark = "$LogDir\targets.done"
$host.UI.RawUI.WindowTitle = "NEXA targets: $Targets"
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$env:PATH = "$DK;" + $env:PATH
$env:CMAKE_BUILD_PARALLEL_LEVEL = "$Parallel"
$env:TMP = "$Root\builds\ue\tmp"; $env:TEMP = $env:TMP
$env:NEXA_LEARNING_RECORD = 'off'
$code = -1
try {
  Set-Content -LiteralPath $Log -Value "targets $Targets suites $Suites $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
  Set-Location -LiteralPath $Root
  & "$DK\cmake.exe" --preset $Preset 2>&1 | Add-Content -LiteralPath $Log -Encoding utf8
  $list = @($Targets -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
  $buildArgs = @('--build', '--preset', $Preset, '--target') + $list
  & "$DK\cmake.exe" @buildArgs 2>&1 | Add-Content -LiteralPath $Log -Encoding utf8
  $build = $LASTEXITCODE
  if ($build -ne 0) { Add-Content -LiteralPath $Log -Value "BUILD FAILED exit=$build" -Encoding utf8; $code = $build }
  elseif ($Suites) {
    & "$DK\ctest.exe" --preset $Preset -R $Suites 2>&1 | Add-Content -LiteralPath $Log -Encoding utf8
    $code = $LASTEXITCODE
    Add-Content -LiteralPath $Log -Value ($(if ($code -eq 0) { "SUITES PASSED $Suites" } else { "SUITES FAILED $Suites exit=$code" })) -Encoding utf8
  } else { $code = 0; Add-Content -LiteralPath $Log -Value "BUILD PASSED" -Encoding utf8 }
} catch {
  Add-Content -LiteralPath $Log -Value "HARNESS ERROR: $_" -Encoding utf8
} finally {
  Set-Content -LiteralPath $Mark -Value "exit=$code log=$Log" -Encoding utf8
}
