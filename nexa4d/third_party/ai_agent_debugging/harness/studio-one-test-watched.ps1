# Agent harness: build the Studio editor target (UBT) and run ONE automation test filter headless, in a visible window
# that closes itself when done. For the tight loop on one Studio test (the full chain stays the gate). The marker is
# written in finally, so a watcher is told the run ended however it ended. Everything stays on D:.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\studio-one-test-watched.ps1 -Filter NexaStudio.Experience.P10_16
param([string]$Filter = 'NexaStudio.Experience.P10_16', [switch]$SkipBuild)
$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4'; $N4 = Join-Path $Root 'nexa4d'
$UE = 'E:\dekstop application\software\UE_5.8'
$Proj = Join-Path $N4 'frontend\studio\NexaStudio.uproject'
$Out = Join-Path $N4 'builds\ue'
$Dir = Join-Path $N4 'third_party\ai_agent_debugging\logs\studio'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Reports = Join-Path $Dir "one-test-$stamp"
$Log = Join-Path $Dir "one-test-$stamp.log"
$Mark = Join-Path $Dir 'one-test.done'
foreach ($d in @($Out, "$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\UBT", "$Out\UBA", "$Out\profile\LocalAppData", "$Out\profile\AppData", $Dir, $Reports)) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'; $env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"; $env:UBT_WORKING_DIR = "$Out\UBT"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$host.UI.RawUI.WindowTitle = "NEXA Studio: build and run $Filter (agent)"
$exit = -1
try {
  Add-Content -LiteralPath $Log -Encoding utf8 -Value "studio one test: $Filter ($stamp)"
  if (-not $SkipBuild) {
    Add-Content -LiteralPath $Log -Encoding utf8 -Value "build: UBT NexaStudioEditor Win64 Development"
    & "$UE\Engine\Build\BatchFiles\Build.bat" NexaStudioEditor Win64 Development -Project="$Proj" -WaitMutex -NoHotReload -Log="$Dir\ubt-$stamp.log" -UBATraceOutputFile="$Out\UBA\Trace-$stamp.uba" 2>&1 | ForEach-Object { "$_" } | Add-Content -LiteralPath $Log -Encoding utf8
    $exit = $LASTEXITCODE
    if ($exit -ne 0) { Add-Content -LiteralPath $Log -Encoding utf8 -Value "BUILD FAILED exit=$exit"; return }
  }
  Add-Content -LiteralPath $Log -Encoding utf8 -Value "tests: Automation RunTests $Filter"
  & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Proj" -ExecCmds="Automation RunTests $Filter; Quit" -unattended -nosplash -nullrhi -nop4 -ReportExportPath="$Reports" -abslog="$Dir\tests-$stamp.log" | Out-Null
  $exit = $LASTEXITCODE
  $idx = Join-Path $Reports 'index.json'
  if (Test-Path $idx) {
    $rep = Get-Content -LiteralPath $idx -Raw | ConvertFrom-Json
    Add-Content -LiteralPath $Log -Encoding utf8 -Value "tests: succeeded=$($rep.succeeded) failed=$($rep.failed) total=$($rep.totalTests)"
    foreach ($t in $rep.tests) {
      Add-Content -LiteralPath $Log -Encoding utf8 -Value "  [$($t.state)] $($t.fullTestPath)"
      foreach ($e in $t.entries) { if ($e.event.type -eq 'Error' -or $e.event.type -eq 'Warning') { Add-Content -LiteralPath $Log -Encoding utf8 -Value "      $($e.event.type): $($e.event.message)" } }
    }
    if ($rep.failed -gt 0) { $exit = 1 }
  } else { Add-Content -LiteralPath $Log -Encoding utf8 -Value "tests: no report produced"; $exit = 2 }
} finally {
  Set-Content -LiteralPath $Mark -Value "exit=$exit log=$Log" -Encoding utf8
}
