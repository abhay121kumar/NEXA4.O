# Agent harness (2026-10-24): the owner's run of 17:44 said again to the real Studio, photographed after each sentence:
# at the owner's 1200x572 (after a warm-up whose pictures are not used) and at 1920x1080.
#   - from "make ground floor house" (its answers come from the answer cache on this machine, as in the owner's run;
#     NexaCacheSummary says whether the model was asked), then the owner's sentences in order. Added at the end (not the
#     owner's): "remove front door" and "remove the back door", so the last pictures show a side said before the name.
#   - the owner's first sentence, "create only ground floor house where", alone: it was refused before anything was
#     asked; it is now read as a request to make a ground floor house, whose answer is not kept on this machine. Its
#     reply is the "NexaSaid" line of its log. -NexaNoModel does not stop the answer cache from starting the model on a
#     miss (19:06 on 2026-10-24 it started loading and was stopped when the run ended), so this run takes about 4 minutes.
# The owner's own files are not touched: the learning record is off and taught phrases go to a scratch file. The marker
# is written in finally.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\pictures-owner1744.ps1
param([int]$WatchdogSeconds = 600)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$Dir  = "$Root\third_party\ai_agent_debugging\logs\harness"
$Mark = "$Dir\owner1744-pictures.done"
New-Item -ItemType Directory -Force -Path $Dir, "$Root\third_party\ai_agent_debugging\logs\app", "$Root\third_party\ai_agent_debugging\scratch\owner1744" | Out-Null
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA: the owner''s run of 17:44 said again (agent)'
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$env:NEXA_LEARNING_RECORD = 'off'
$env:NEXA_TAUGHT_WORDS = "$Root\third_party\ai_agent_debugging\scratch\owner1744\taught-words.json"
if (Test-Path -LiteralPath $env:NEXA_TAUGHT_WORDS) { Remove-Item -LiteralPath $env:NEXA_TAUGHT_WORDS -Force }
$prompt = 'make ground floor house'
$sentences = @('good', 'remove chimini', 'make roof flat', 'add chimini', 'delete chimini', 'delete chimini', 'remove roof', 'undo',
               'add 20 windows', 'add 100 door', 'remove front door', 'remove door', 'remove door', 'add two door',
               'remove front door', 'remove the back door') -join '|'
$taken = @()
try {
  # label, width, height, first sentence, the conversation after it
  foreach ($run in @(@('owner1744-1200x572-warmup', 1200, 572, '', ''), @('owner1744-1200x572', 1200, 572, $prompt, $sentences),
                     @('owner1744-1920x1080', 1920, 1080, $prompt, $sentences), @('owner1744-first-1200x572', 1200, 572, 'create only ground floor house where', ''))) {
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
