# Agent harness (2026-10-14): ONE sentence the rules do not read, said to the REAL Studio with the local model IN USE,
# to measure the closed reading's seconds and the frame rate while it runs (the owner's run of 14 Oct: 65.2 s and
# 37.8 s at 59 fps; through the CLI 12-31 s). The home is the owner's own saved understanding, built on load in
# seconds; the Studio is stopped once the reading has landed in its log, or by the watchdog. No pictures: a frame
# readback beside a loading 5 GB model crashes D3D12. Everything stays on D:; the marker is written in finally.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\studio-reading-measure.ps1 -Label before
param([string]$Label = 'reading', [string]$Sentence = "I'd like the upstairs to sit half a metre higher", [int]$WatchdogSeconds = 480, [int]$ResX = 1200, [int]$ResY = 572)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$host.UI.RawUI.WindowTitle = "NEXA reading measurement: $Label (agent)"
$stamp   = Get-Date -Format 'yyyyMMdd-HHmmss'
$gameLog = "$Root\third_party\ai_agent_debugging\logs\app\reading-$Label-$stamp.log"
$log     = "$Root\third_party\ai_agent_debugging\logs\harness\reading-measure.log"
$marker  = "$Root\third_party\ai_agent_debugging\logs\harness\reading-measure.done"
$Understanding = "$Root\frontend\studio\Saved\understandings\last.json"
New-Item -ItemType Directory -Force -Path "$Root\third_party\ai_agent_debugging\logs\harness", "$Root\third_party\ai_agent_debugging\logs\app" | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$result = 'not measured'
try {
  Log "label: $Label | sentence: $Sentence | understanding: $Understanding"
  $args = @("`"$Proj`"", '-game', '-windowed', "-resx=$ResX", "-resy=$ResY", '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
            "-NexaUnderstanding=`"$Understanding`"", "-NexaConversation=`"$Sentence`"", "-abslog=`"$gameLog`"")
  $p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $args -PassThru -WindowStyle Minimized
  Log "started pid $($p.Id)"
  $deadline = (Get-Date).AddSeconds($WatchdogSeconds)
  $landed = $null
  while (-not $p.HasExited -and (Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 3
    if (Test-Path -LiteralPath $gameLog) {
      $m = Select-String -LiteralPath $gameLog -Pattern 'NexaClosedReading: "[^"]*" -> ' | Select-Object -First 1
      if ($m) { $landed = $m.Line; break }
    }
  }
  if ($landed) { Log "reading landed: $($landed.Substring([math]::Max(0, $landed.IndexOf('NexaClosedReading'))))"; $result = 'landed' }
  elseif ($p.HasExited) { Log "the Studio exited before any reading (code $($p.ExitCode))"; $result = 'exited early' }
  else { Log 'watchdog: no reading'; $result = 'watchdog' }
  if (-not $p.HasExited) { Start-Sleep -Seconds 3; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Log 'studio stopped' }
  Start-Sleep -Seconds 2
  Get-Process -Name 'llama-server' -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue; Log "stopped a model runtime left behind (pid $($_.Id))" }
  if (Test-Path -LiteralPath $gameLog) {
    $text = Get-Content -LiteralPath $gameLog -Raw -Encoding UTF8
    foreach ($pat in @('NexaModel: [^\r\n]*', 'NexaUnderstandingLoaded: [^\r\n]*', 'NexaWorld: [^\r\n]*', 'NexaConversation: [^\r\n]*', 'NexaClosedReading: [^\r\n]*',
                       'The model runtime is ready[^\r\n]*', 'Model request : [^\r\n]*', 'NexaRuntime: cpu=[^\r\n]*', 'Fatal error[^\r\n]*', 'Assertion failed[^\r\n]*')) {
      foreach ($m in [regex]::Matches($text, $pat)) { Log "log: $($m.Value.Substring(0, [math]::Min(200, $m.Value.Length)))" }
    }
  }
} catch { Log "HARNESS ERROR: $_" } finally {
  Log "STAGE END: $result | $gameLog"
  Set-Content -LiteralPath $marker -Value "$result | $gameLog | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
}
