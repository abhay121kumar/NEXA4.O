# The construction boundary alone, in the REAL application, with NO model loaded.
#
# -NexaUnderstanding=<file> replays a saved understanding through LoadUnderstanding -> BuildFromUnderstanding, which
# is the same construction path a live run takes once the model has answered. No model is started, so this runs in
# seconds instead of a quarter of an hour, and screenshots are safe (a frame readback beside a resident 5 GB model
# crashed D3D12 once).
#
# This separates two questions that were being conflated: "does understanding finish in a usable time" (it does not)
# and "does construction lay rooms out" (this run answers that).
param(
  [Parameter(Mandatory = $true)][string]$Understanding,
  [string]$Label = 'construction',
  [string]$Then = ''   # a sentence said after the understanding is built, photographed as capturefter.png
)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$host.UI.RawUI.WindowTitle = "NEXA construction check: $Label"

$stamp   = Get-Date -Format 'yyyyMMdd-HHmmss'
$shotDir = "$Root\third_party\ai_agent_debugging\pictures\live-verify\$Label-$stamp"
$gameLog = "$Root\third_party\ai_agent_debugging\logs\app\app-construction-$stamp.log"
$log     = "$Root\third_party\ai_agent_debugging\logs\harness\app-construction.log"
$marker  = "$Root\third_party\ai_agent_debugging\logs\harness\app-construction.done"
New-Item -ItemType Directory -Force -Path $shotDir, "$Root\third_party\ai_agent_debugging\logs\harness", "$Root\third_party\ai_agent_debugging\logs\app" | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }

foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"

Log "understanding: $Understanding"
Log "pictures     : $shotDir"

$args = @("`"$Proj`"", '-game', '-windowed', '-resx=1600', '-resy=900', '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
          "-NexaUnderstanding=`"$Understanding`"", "-NexaUiShot=`"$shotDir`"", "-abslog=`"$gameLog`"")
if ($Then) { $args += @("-NexaCapture=`"$shotDir\capture`"", "-NexaThen=`"$Then`""); Log "then         : $Then" }
$p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $args -PassThru -WindowStyle Minimized
Log "started pid $($p.Id)"
$deadline = (Get-Date).AddSeconds(240)
while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 }
if (-not $p.HasExited) { Log 'watchdog: stopping'; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
else { Log "exited with code $($p.ExitCode)" }

$shots = @(Get-ChildItem -LiteralPath $shotDir -Filter *.png -ErrorAction SilentlyContinue)
Log "$($shots.Count) picture(s)"
$text = if (Test-Path -LiteralPath $gameLog) { Get-Content -LiteralPath $gameLog -Raw -Encoding UTF8 } else { '' }
foreach ($pat in @('NexaUnderstandingLoaded: [^\r\n]*', 'NexaBuild: [^\r\n]*', 'NexaSelection: [^\r\n]*',
                   'NexaRefus[^\r\n]*', 'NexaGate: [^\r\n]*', 'NexaCancel: [^\r\n]*', 'NexaEntities[^\r\n]*',
                   'space.layout[^\r\n]*', 'SPACES_NOT_LAID_OUT[^\r\n]*', 'storey-envelope[^\r\n]*',
                   'Fatal error[^\r\n]*', 'Assertion failed[^\r\n]*')) {
  foreach ($m in [regex]::Matches($text, $pat)) { Log "log: $($m.Value.Substring(0, [math]::Min(250, $m.Value.Length)))" }
}
Log "STAGE END: $($shots.Count) picture(s) under $shotDir"
Set-Content -LiteralPath $marker -Value "$($shots.Count) | $shotDir | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
