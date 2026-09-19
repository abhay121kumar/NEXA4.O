param([switch]$Baseline)
$ErrorActionPreference = 'Stop'
$NexaRoot = 'D:\personal project\NEXA-4\nexa4d'
Set-Location -LiteralPath $NexaRoot
$Evidence = Join-Path $NexaRoot ('builds\bridge-review-20260919\' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $Evidence -Force | Out-Null
$env:TMP = $Evidence; $env:TEMP = $Evidence
$env:PYTHONDONTWRITEBYTECODE = '1'
$env:PATH = "$NexaRoot\..\only_for_testing\future_testing\tools\w64devkit\bin;" + $env:PATH
$Exit = 1
Start-Transcript -Path (Join-Path $Evidence 'verification.log')
try {
  & cmake --preset windows-x64-release
  if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
  if ($Baseline) {
    & cmake --build --preset windows-x64-release --target request_bridge_tests --parallel 2
  } else {
    & cmake --build --preset windows-x64-release --parallel 2
  }
  if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
  if ($Baseline) { & ctest --test-dir builds/windows-x64/release -R '^unit_request_bridge$' --output-on-failure 2>&1 | Tee-Object -FilePath (Join-Path $Evidence 'ctest.log') }
  else { & ctest --test-dir builds/windows-x64/release --output-on-failure 2>&1 | Tee-Object -FilePath (Join-Path $Evidence 'ctest.log') }
  $Exit = $LASTEXITCODE
  if (-not $Baseline) {
    & powershell -NoProfile -ExecutionPolicy Bypass -File tools/validation/check-dependencies.ps1
    if ($LASTEXITCODE -ne 0) { $Exit = 1 }
  }
} catch { Write-Host $_; $Exit = 1 }
finally {
  Write-Host "BRIDGE VERIFICATION COMPLETE: exit=$Exit evidence=$Evidence"
  Stop-Transcript
  Set-Content -LiteralPath (Join-Path $Evidence 'COMPLETE.txt') -Value $Exit
  [Console]::Beep(700,250)
}
exit $Exit
