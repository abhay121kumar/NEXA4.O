# Agent harness (2026-10-28, the outcome contract): the owner's two-storey sentence (its answers come from the answer
# cache on this machine) photographed after each of these sentences, at 1920x1080 and at the owner's 1200x572:
#   make the first floor 50 cm taller   the reply's Requested / Assumed / Verified / Now, the First Floor measured
#   explain                             the whole account of that reply
#   take that back                      the home exactly as it was, checked
# The owner's own files are not touched: the learning record is off and taught phrases go to a scratch file. The marker
# is written in finally.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\pictures-outcome.ps1
param([int]$WatchdogSeconds = 600, [string]$Prompt = 'Create a small two-storey family home with a ground floor and a first floor.',
      [string]$Sentences = '',   # '|'-joined sentences said after the build; empty: the journey's three below (the owner's run of 18:36 is replayed with 'make roof flat|add two windows|explain')
      [switch]$AllowModel,       # G1 (2026-10-29): a new brief needs the local model; without this switch the run uses kept answers only (-NexaNoModel)
      [switch]$SmallFirst,       # 2026-10-30: the owner's 1200x572 first, after a short warm-up at that size with nothing said (a 1200x572 window opened right after a 1920x1080 one comes out 1120x560; the next one is exact), then 1920x1080
      [string]$Label = 'outcome',
      [string]$Understanding = '',   # 2026-10-31: a saved answer to start from (-NexaUnderstanding=) instead of a sentence said, with no model
      [int]$WaitShots = 0,           # 2026-11-04: a picture every N seconds while the model works (0: none), as a person watches the wait
      [string]$WaitSay = '',         # 2026-11-04: one sentence said while the model works, as the owner asked "why it is taking much time?"
      [int]$WaitSayAfter = 90)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$Dir  = "$Root\third_party\ai_agent_debugging\logs\harness"
$Mark = "$Dir\outcome-pictures.done"
New-Item -ItemType Directory -Force -Path $Dir, "$Root\third_party\ai_agent_debugging\logs\app", "$Root\third_party\ai_agent_debugging\scratch\outcome" | Out-Null
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA: the outcome contract, photographed (agent)'
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$env:NEXA_LEARNING_RECORD = 'off'
$env:NEXA_TAUGHT_WORDS = "$Root\third_party\ai_agent_debugging\scratch\outcome\taught-words.json"
if (Test-Path -LiteralPath $env:NEXA_TAUGHT_WORDS) { Remove-Item -LiteralPath $env:NEXA_TAUGHT_WORDS -Force }
$prompt = $Prompt
$sentences = if ($Sentences) { $Sentences } else { @('make the first floor 50 cm taller', 'explain', 'take that back') -join '|' }
$taken = @()
$runs = @(@("$Label-1920x1080", 1920, 1080, $prompt, $sentences), @("$Label-1200x572", 1200, 572, $prompt, $sentences))
if ($SmallFirst) { $runs = @(@("$Label-warmup-1200x572", 1200, 572, '', ''), @("$Label-1200x572", 1200, 572, $prompt, $sentences), @("$Label-1920x1080", 1920, 1080, $prompt, $sentences)) }
try {
  foreach ($run in $runs) {
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $label = $run[0]
    $shots = "$Root\third_party\ai_agent_debugging\pictures\live-verify\$label-$stamp"
    $gameLog = "$Root\third_party\ai_agent_debugging\logs\app\$label-$stamp.log"
    New-Item -ItemType Directory -Force -Path $shots | Out-Null
    $argv = @("`"$Proj`"", '-game', '-windowed', "-resx=$($run[1])", "-resy=$($run[2])", '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
              "-NexaUiShot=`"$shots`"", "-abslog=`"$gameLog`"")
    if (-not $AllowModel) { $argv += '-NexaNoModel' }
    if ($Understanding -and $run[4]) { $argv += "-NexaUnderstanding=`"$Understanding`"" }
    elseif ($run[3]) { $argv += "-NexaSay=`"$($run[3])`"" }
    if ($run[4]) { $argv += "-NexaConversation=`"$($run[4])`"" }
    if ($WaitShots -gt 0 -and $run[3]) { $argv += "-NexaWaitShots=$WaitShots" }
    if ($WaitSay -and $run[3]) { $argv += "-NexaWaitSay=`"$WaitSay`""; $argv += "-NexaWaitSayAfter=$WaitSayAfter" }
    $p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $argv -PassThru -WindowStyle Minimized
    $deadline = (Get-Date).AddSeconds($WatchdogSeconds)
    while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 }
    if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Get-Process -Name 'llama-server' -ErrorAction SilentlyContinue | Stop-Process -Force; $taken += "$label (watchdog)" } else { $taken += $label }
  }
} finally {
  Set-Content -LiteralPath $Mark -Value ('taken=' + ($taken -join ',') + ' | ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
