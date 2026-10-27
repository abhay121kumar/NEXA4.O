# Agent harness (2026-10-23): the owner's run of 22:55 said again to the real Studio, from the same first sentence (its
# answers come from the answer cache on this machine, as in the owner's run; NexaCacheSummary says whether the model was
# asked), then the owner's sentences in order, photographed after each: at the owner's 1200x572 (after a warm-up whose
# pictures are not used) and at 1920x1080.
# Left out: the owner's "remove the Roof", typed only because "remove the rood" had been answered "Did you mean the
# Roof?"; "remove the rood" now takes the roof away itself. Added at the end (not the owner's): "take back" three times,
# so the last pictures show the home taken back to after removals, with its clock at the end of the build.
# The owner's own files are not touched: the learning record is off and taught phrases go to a scratch file. The marker
# is written in finally.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\pictures-owner2255.ps1
param([int]$WatchdogSeconds = 600)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$Dir  = "$Root\third_party\ai_agent_debugging\logs\harness"
$Mark = "$Dir\owner2255-pictures.done"
New-Item -ItemType Directory -Force -Path $Dir, "$Root\third_party\ai_agent_debugging\logs\app", "$Root\third_party\ai_agent_debugging\scratch\owner2255" | Out-Null
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA: the owner''s run of 22:55 said again (agent)'
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$env:NEXA_LEARNING_RECORD = 'off'
$env:NEXA_TAUGHT_WORDS = "$Root\third_party\ai_agent_debugging\scratch\owner2255\taught-words.json"
if (Test-Path -LiteralPath $env:NEXA_TAUGHT_WORDS) { Remove-Item -LiteralPath $env:NEXA_TAUGHT_WORDS -Force }
$prompt = 'Create a small two-storey family home with a ground floor and a first floor.'
$sentences = @('make roof flat', 'add 3 chimini',
               'why you have added three different size of chimini ? why not same size? when i am seeing the demision size then that is same but in original in ui you can see size is differ.',
               'undo', 'add 20 windows', 'add 4 windows', 'remove the rood', 'remove first floor', 'remove fornt door',
               'you done wrong because if you remove the front door then how user can enter into the room house?',
               'take back', 'take back', 'take back') -join '|'
$taken = @()
try {
  foreach ($size in @(@(1200, 572, '-warmup'), @(1200, 572, ''), @(1920, 1080, ''))) {
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $label = 'owner2255-' + $size[0] + 'x' + $size[1] + $size[2]
    $shots = "$Root\third_party\ai_agent_debugging\pictures\live-verify\$label-$stamp"
    $gameLog = "$Root\third_party\ai_agent_debugging\logs\app\$label-$stamp.log"
    New-Item -ItemType Directory -Force -Path $shots | Out-Null
    $argv = @("`"$Proj`"", '-game', '-windowed', "-resx=$($size[0])", "-resy=$($size[1])", '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
              "-NexaUiShot=`"$shots`"", "-abslog=`"$gameLog`"", '-NexaNoModel')
    if (-not $size[2]) { $argv += @("-NexaSay=`"$prompt`"", "-NexaConversation=`"$sentences`"") }
    $p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $argv -PassThru -WindowStyle Minimized
    $deadline = (Get-Date).AddSeconds($WatchdogSeconds)
    while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 }
    if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Get-Process -Name 'llama-server' -ErrorAction SilentlyContinue | Stop-Process -Force; $taken += "$label (watchdog)" } else { $taken += $label }
  }
} finally {
  Set-Content -LiteralPath $Mark -Value ('taken=' + ($taken -join ',') + ' | ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
