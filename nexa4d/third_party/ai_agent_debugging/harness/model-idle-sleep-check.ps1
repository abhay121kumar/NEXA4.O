# Agent harness (N10 system design, 2026-10-19): the model runtime goes to sleep after idle seconds and its memory leaves,
# then wakes on the next question. The Studio loads the saved home, says one sentence the rules do not read (the model
# is started and reads it), then nothing for a while; the runtime line (NexaRuntime: model_mem=) must show the memory
# fall once the idle time has passed. NEXA_MODEL_IDLE_SLEEP_S is set short for the check. The marker is written in finally.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\model-idle-sleep-check.ps1
param([int]$IdleSeconds = 40, [int]$WatchdogSeconds = 420, [int]$ResX = 1200, [int]$ResY = 572)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$host.UI.RawUI.WindowTitle = 'NEXA model idle sleep check (agent)'
$stamp   = Get-Date -Format 'yyyyMMdd-HHmmss'
$gameLog = "$Root\third_party\ai_agent_debugging\logs\app\idle-sleep-$stamp.log"
$log     = "$Root\third_party\ai_agent_debugging\logs\harness\idle-sleep-check.log"
$marker  = "$Root\third_party\ai_agent_debugging\logs\harness\idle-sleep-check.done"
$Understanding = "$Root\qa\tests\fixtures\baseline-v4-20261001\run1-20261001-0054.json"
New-Item -ItemType Directory -Force -Path "$Root\third_party\ai_agent_debugging\logs\harness", "$Root\third_party\ai_agent_debugging\logs\app" | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$env:NEXA_MODEL_IDLE_SLEEP_S = "$IdleSeconds"
$env:NEXA_ANSWER_CACHE = 'off'   # the sentence must reach the model
$result = 'not measured'
try {
  Log "idle sleep after $IdleSeconds s; understanding: $Understanding"
  $args = @("`"$Proj`"", '-game', '-windowed', "-resx=$ResX", "-resy=$ResY", '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
            "-NexaUnderstanding=`"$Understanding`"", "-NexaConversation=`"I'd like the upstairs to sit half a metre higher`"", "-abslog=`"$gameLog`"")
  $p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $args -PassThru -WindowStyle Minimized
  Log "started pid $($p.Id)"
  $deadline = (Get-Date).AddSeconds($WatchdogSeconds)
  $readingAt = $null
  while (-not $p.HasExited -and (Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 5
    if (-not $readingAt -and (Test-Path -LiteralPath $gameLog)) {
      $m = Select-String -LiteralPath $gameLog -Pattern 'NexaClosedReading: "[^"]*" -> ' | Select-Object -First 1
      if ($m) { $readingAt = Get-Date; Log 'the reading landed; now idle' }
    }
    # once the reading landed, wait the idle time and two runtime lines more (the idle line comes every 60 s)
    if ($readingAt -and ((Get-Date) - $readingAt).TotalSeconds -gt ($IdleSeconds + 130)) { break }
  }
  if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Log 'studio stopped' }
  Start-Sleep -Seconds 2
  Get-Process -Name 'llama-server' -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue; Log "stopped a model runtime left behind (pid $($_.Id))" }
  if (Test-Path -LiteralPath $gameLog) {
    $text = Get-Content -LiteralPath $gameLog -Raw -Encoding UTF8
    foreach ($pat in @('Starting the model runtime[^\r\n]*', 'The model runtime is ready[^\r\n]*', 'NexaClosedReading: [^\r\n]*', 'NexaRuntime: cpu=[^\r\n]*', 'NexaCacheSummary[^\r\n]*')) {
      foreach ($m in [regex]::Matches($text, $pat)) { Log "log: $($m.Value.Substring(0, [math]::Min(230, $m.Value.Length)))" }
    }
    $mems = @([regex]::Matches($text, 'model_mem=(\d+) MB') | ForEach-Object { [int]$_.Groups[1].Value })
    $max = if ($mems.Count) { ($mems | Measure-Object -Maximum).Maximum } else { -1 }
    $last = if ($mems.Count) { $mems[-1] } else { -1 }
    $result = if ($max -gt 1000 -and $last -lt ($max / 4)) { "slept: model memory $max MB -> $last MB" } elseif ($max -gt 1000) { "did not sleep in time: $max MB -> $last MB" } else { "no model memory seen (max $max)" }
    Log "result: $result"
  }
  $srv = "$Root\logs\model\nexa-llama-server.log"
  if (Test-Path -LiteralPath $srv) { foreach ($m in (Select-String -LiteralPath $srv -Pattern 'sleep|wake|idle' | Select-Object -Last 6)) { Log "server: $($m.Line.Substring(0, [math]::Min(200, $m.Line.Length)))" } }
} catch { Log "HARNESS ERROR: $_" } finally {
  Log "STAGE END: $result | $gameLog"
  Set-Content -LiteralPath $marker -Value "$result | $gameLog | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
}
