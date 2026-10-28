# Agent harness (2026-10-27, inside the home): the owner's "make ground floor house" (its answers come from the answer
# cache on this machine) photographed after each of these sentences, at 1920x1080 and at the owner's 1200x572:
#   show inside            the shell as glass, the rooms, the fittings, the water, drains and wiring
#   only the water supply  one system alone, from the mains under the front boundary to every tap
#   show all               everything again, still looking inside
#   real view              the shell solid again
# The owner's own files are not touched: the learning record is off and taught phrases go to a scratch file. The marker
# is written in finally.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\pictures-inside.ps1
param([int]$WatchdogSeconds = 600, [string]$Prompt = 'Create a small two-storey family home with a ground floor and a first floor')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$Dir  = "$Root\third_party\ai_agent_debugging\logs\harness"
$Mark = "$Dir\inside-pictures.done"
New-Item -ItemType Directory -Force -Path $Dir, "$Root\third_party\ai_agent_debugging\logs\app", "$Root\third_party\ai_agent_debugging\scratch\inside" | Out-Null
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA: inside the home, photographed (agent)'
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$env:NEXA_LEARNING_RECORD = 'off'
$env:NEXA_TAUGHT_WORDS = "$Root\third_party\ai_agent_debugging\scratch\inside\taught-words.json"
if (Test-Path -LiteralPath $env:NEXA_TAUGHT_WORDS) { Remove-Item -LiteralPath $env:NEXA_TAUGHT_WORDS -Force }
# 2026-10-28 (the second pass): the owner's own two-storey sentence of 28 Oct by default (its answers are in the cache too)
$prompt = $Prompt
$sentences = @('show inside', 'real view', 'show inside') -join '|'
$taken = @()
try {
  foreach ($run in @(@('inside-1920x1080', 1920, 1080, $prompt, $sentences), @('inside-1200x572', 1200, 572, $prompt, $sentences))) {
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $label = $run[0]
    $shots = "$Root\third_party\ai_agent_debugging\pictures\live-verify\$label-$stamp"
    $gameLog = "$Root\third_party\ai_agent_debugging\logs\app\$label-$stamp.log"
    New-Item -ItemType Directory -Force -Path $shots | Out-Null
    $argv = @("`"$Proj`"", '-game', '-windowed', "-resx=$($run[1])", "-resy=$($run[2])", '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
              "-NexaUiShot=`"$shots`"", "-abslog=`"$gameLog`"", '-NexaNoModel')
    if ($run[3]) { $argv += "-NexaSay=`"$($run[3])`"" }
    if ($run[4]) { $argv += "-NexaConversation=`"$($run[4])`"" }
    $p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $argv -PassThru -WindowStyle Minimized
    $deadline = (Get-Date).AddSeconds($WatchdogSeconds)
    while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 }
    if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Get-Process -Name 'llama-server' -ErrorAction SilentlyContinue | Stop-Process -Force; $taken += "$label (watchdog)" } else { $taken += $label }
  }
} finally {
  Set-Content -LiteralPath $Mark -Value ('taken=' + ($taken -join ',') + ' | ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
