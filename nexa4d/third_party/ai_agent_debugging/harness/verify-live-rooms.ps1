# Verify the space-layout fix in the REAL application, not the CLI.
#
# Same binary, same project, same flags as tools/build/run-nexa.ps1, with three additions:
#   -NexaSay=        the sentence typed in, exactly as a person would type it
#   -NexaUiShot=     where the application saves its own screenshots
#   -RenderOffScreen a window on the owner's desktop gets covered or minimised and then captures nothing
#
# No picture is taken while the model loads: the delay holds the camera off until the passes have landed. That
# readback crashed D3D12 once and must not be repeated.
param(
  [int]$DelaySeconds = 480,
  [string]$Sentence = 'Create a two-storey family home with three bedrooms, a kitchen and two bathrooms.',
  # 2026-10-01 (C1-W2-DO): sentences said after the request is understood, separated by '|'; each step is photographed
  [string]$Conversation = '',
  # how long the application may run before the watchdog stops it; 0 = the camera delay plus 300 s
  [int]$WatchdogSeconds = 0
)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$host.UI.RawUI.WindowTitle = 'NEXA live verify: rooms'

$stamp   = Get-Date -Format 'yyyyMMdd-HHmmss'
$shotDir = "$Root\third_party\ai_agent_debugging\pictures\live-verify\$stamp"
$gameLog = "$Root\third_party\ai_agent_debugging\logs\app\live-verify-$stamp.log"
$log     = "$Root\third_party\ai_agent_debugging\logs\harness\live-verify.log"
$marker  = "$Root\third_party\ai_agent_debugging\logs\harness\live-verify.done"
New-Item -ItemType Directory -Force -Path $shotDir, "$Root\third_party\ai_agent_debugging\logs\harness", "$Root\third_party\ai_agent_debugging\logs\app" | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }

foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"

Log "sentence : $Sentence"
Log "pictures : $shotDir  (camera held off for $DelaySeconds s)"
Log "app log  : $gameLog"

$args = @("`"$Proj`"", '-game', '-windowed', '-resx=1600', '-resy=900', '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
          "-NexaSay=`"$Sentence`"", "-NexaUiShot=`"$shotDir`"", "-NexaUiShotDelay=$DelaySeconds", "-abslog=`"$gameLog`"")
if ($Conversation) { $args += "-NexaConversation=`"$Conversation`""; Log "conversation: $Conversation" }
$p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $args -PassThru -WindowStyle Minimized
Log "started pid $($p.Id)"

$deadline = (Get-Date).AddSeconds($(if ($WatchdogSeconds -gt 0) { $WatchdogSeconds } else { $DelaySeconds + 300 }))
while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 15 }
if (-not $p.HasExited) { Log 'watchdog: stopping the application'; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Start-Sleep -Seconds 3 }
else { Log "the application exited with code $($p.ExitCode)" }
Get-Process llama-server -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue

$shots = @(Get-ChildItem -LiteralPath $shotDir -Filter *.png -ErrorAction SilentlyContinue)
foreach ($s in $shots) { Log "picture: $($s.Name)  $([math]::Round($s.Length / 1KB)) KB" }

# The lines that say whether the thing being verified actually happened.
$text = if (Test-Path -LiteralPath $gameLog) { Get-Content -LiteralPath $gameLog -Raw -Encoding UTF8 } else { '' }
foreach ($pat in @('NexaConversation: [^\r\n]*', 'NexaPrompt: [^\r\n]*', 'NexaUnderstood: [^\r\n]*', 'NexaUnderstanding: [^\r\n]*',
                   'NexaBuild: [^\r\n]*', 'NexaSelection: [^\r\n]*', 'NexaGate: [^\r\n]*', 'NexaCancel: [^\r\n]*',
                   'space.layout[^\r\n]*', 'SPACES_NOT_LAID_OUT[^\r\n]*', 'Fatal error[^\r\n]*', 'Assertion failed[^\r\n]*')) {
  foreach ($m in [regex]::Matches($text, $pat)) { Log "log: $($m.Value.Substring(0, [math]::Min(230, $m.Value.Length)))" }
}
$status = if ($shots.Count -ge 3) { 'PICTURES TAKEN' } else { 'NO PICTURES' }
Log "STAGE END: $status - $($shots.Count) picture(s) under $shotDir"
Set-Content -LiteralPath $marker -Value "$status | $($shots.Count) | $shotDir | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
Write-Host ''; Write-Host "==== LIVE VERIFY $status ====" -ForegroundColor $(if ($shots.Count -ge 3) { 'Green' } else { 'Red' })

