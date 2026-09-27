# Visible, self-reporting: the Studio (editor -game, rendered off-screen, no model loaded) brings back a saved
# understanding, builds its world through the same code the app uses, and photographs it: creating, resting, selected,
# assembled, from above, from below. The pictures are the evidence for "recognisable"; the log says what was built.
#   powershell -File studio-shot.ps1 -Understanding <path to understanding.json> -Out <folder>
param([string]$Understanding, [string]$Out)
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
if (-not $Out) { $Out = "$Root\third_party\ai_agent_debugging\pictures\understanding-shots\$(Get-Date -Format 'yyyyMMdd-HHmmss')" }
$host.UI.RawUI.WindowTitle = 'NEXA studio shot: saved understanding -> world -> pictures'
$log = "$Root\third_party\ai_agent_debugging\logs\harness\studio-shot.log"; $marker = "$Root\third_party\ai_agent_debugging\logs\harness\studio-shot.done"
New-Item -ItemType Directory -Force -Path "$Root\third_party\ai_agent_debugging\logs\harness", "$Root\third_party\ai_agent_debugging\logs\app" | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
# everything Unreal writes stays on D: (the same pins the build-and-test script uses)
$UEOut = "$Root\builds\ue"
foreach ($d in @("$UEOut\DDC", "$UEOut\Zen\Data", "$UEOut\tmp", "$UEOut\profile\LocalAppData", "$UEOut\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$UEOut\DDC"; ${env:UE-SharedDataCachePath} = 'None'; $env:TMP = "$UEOut\tmp"; $env:TEMP = "$UEOut\tmp"
$env:LOCALAPPDATA = "$UEOut\profile\LocalAppData"; $env:APPDATA = "$UEOut\profile\AppData"

Log "understanding: $Understanding"
Log "pictures -> $Out"
$gameLog = "$Root\third_party\ai_agent_debugging\logs\app\studio-shot-$(Get-Date -Format 'yyyyMMdd-HHmmss').log"
$args = @("`"$Proj`"", '-game', '-windowed', '-resx=1280', '-resy=720', '-RenderOffScreen', '-nosplash', '-unattended',
          "-NexaUnderstanding=`"$Understanding`"", "-NexaUiShot=`"$Out`"", "-abslog=`"$gameLog`"")
Log "launch: UnrealEditor-Cmd.exe $($args -join ' ')"
$p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $args -PassThru -WindowStyle Minimized
$deadline = (Get-Date).AddSeconds(150)
while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 2 }
if (-not $p.HasExited) { Log 'the game did not quit by itself after the shots; stopping it (150 s watchdog)'; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Start-Sleep -Seconds 2 }
else { Log "the game exited with code $($p.ExitCode)" }
$shots = @(Get-ChildItem -LiteralPath $Out -Filter *.png -ErrorAction SilentlyContinue)
foreach ($s in $shots) { Log "shot: $($s.Name) $([math]::Round($s.Length / 1KB)) KB" }
$text = if (Test-Path -LiteralPath $gameLog) { Get-Content -LiteralPath $gameLog -Raw -Encoding UTF8 } else { '' }
foreach ($pat in @('NexaUnderstandingLoaded: [^\r\n]*', 'NexaBuild: [^\r\n]*', 'NexaFrame: [^\r\n]*actors=\d+[^\r\n]*')) {
  $m = [regex]::Matches($text, $pat) | Select-Object -Last 1
  if ($m) { Log "log: $($m.Value.Substring(0, [math]::Min(220, $m.Value.Length)))" } else { Log "log: no line matching $pat" }
}
$status = if ($shots.Count -ge 3) { 'DONE' } else { 'DONE WITH FAILURES' }
Log "STAGE END: $status - $($shots.Count) pictures under $Out"
Set-Content -LiteralPath $marker -Value "$status | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') | $($shots.Count) pictures | $Out" -Encoding utf8
foreach ($i in 1..3) { [console]::beep(880, 300); Start-Sleep -Milliseconds 200 }
Write-Host ''; Write-Host "==== STUDIO SHOT $status ====" -ForegroundColor $(if ($status -eq 'DONE') { 'Green' } else { 'Red' })
