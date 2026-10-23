# Agent harness (2026-10-23): the typing check in the REAL application, no model. The game mode's -NexaTypingTest types
# "add 2 windows don't 1" into the sentence box through Slate, as a keyboard does, and records whether the words reached
# the box only: the camera did not turn (1 to 4 are its keys), the timeline did not play (Space), and no debug overlay
# exists (the apostrophe was its key in the owner's run of 11:28). The control: "2" with the 3D view focused does turn
# the camera. The result is written as JSON beside the log; the marker is written in finally.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\typing-check.ps1 -Label before-fix
param([string]$Label = 'typing', [int]$WatchdogSeconds = 180,
      [string]$Understanding = 'D:\personal project\NEXA-4\nexa4d\qa\tests\fixtures\owner-20261021-chimney-windows\understanding.json')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$Dir  = "$Root\third_party\ai_agent_debugging\logs\harness"
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Result = "$Dir\typing-check-$Label-$stamp.json"
$gameLog = "$Root\third_party\ai_agent_debugging\logs\app\typing-check-$Label-$stamp.log"
$Mark = "$Dir\typing-check.done"
New-Item -ItemType Directory -Force -Path $Dir, "$Root\third_party\ai_agent_debugging\logs\app" | Out-Null
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = "NEXA typing check: $Label (agent)"
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$verdict = 'NO RESULT'
try {
  $argv = @("`"$Proj`"", '-game', '-windowed', '-resx=1200', '-resy=572', '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
            "-NexaUnderstanding=`"$Understanding`"", "-NexaTypingTest=`"$Result`"", "-abslog=`"$gameLog`"", '-NexaNoModel')
  $p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $argv -PassThru -WindowStyle Minimized
  $deadline = (Get-Date).AddSeconds($WatchdogSeconds)
  while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 3 }
  if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; $verdict = 'WATCHDOG' }
  if (Test-Path -LiteralPath $Result) {
    $j = Get-Content -LiteralPath $Result -Raw -Encoding UTF8 | ConvertFrom-Json
    $verdict = "$($j.verdict) $($j.passed)/$($j.total)"
  }
} finally {
  Set-Content -LiteralPath $Mark -Value "$verdict | $Result | $gameLog | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
}
