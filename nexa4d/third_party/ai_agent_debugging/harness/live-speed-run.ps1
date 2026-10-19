# Agent harness (N10 step 6, 2026-10-19): ONE live run of the frozen home prompt through the REAL Studio with the local
# model allowed, measured by qa/tools/measure-run.py against the frozen speed targets. -Label cold empties the answer
# cache first (the model answers every pass); -Label warm keeps it (the answers are remembered, the runtime must not
# start). After the build the harness says "Make the first floor 50 cm taller." and lets the picture sequence run, so
# the change and the frame rate are in the log too. The cache lives under third_party (never the owner's own cache).
# Everything stays on D:; the marker is written in finally. Nothing else may run on the PC during a cold run.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\live-speed-run.ps1 -Label cold
param([ValidateSet('cold', 'warm')][string]$Label = 'cold', [int]$WatchdogSeconds = 1200, [int]$ResX = 1200, [int]$ResY = 572)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$host.UI.RawUI.WindowTitle = "NEXA live speed run: $Label (agent)"
$stamp    = Get-Date -Format 'yyyyMMdd-HHmmss'
$gameLog  = "$Root\third_party\ai_agent_debugging\logs\app\speed-$Label-$stamp.log"
$shotDir  = "$Root\third_party\ai_agent_debugging\pictures\live-verify\speed-$Label-$stamp"
$log      = "$Root\third_party\ai_agent_debugging\logs\harness\live-speed-run.log"
$marker   = "$Root\third_party\ai_agent_debugging\logs\harness\live-speed-run.done"
$cacheDir = "$Root\third_party\ai_agent_debugging\scratch\n10\cache-live"
$evidence = "$Root\third_party\ai_agent_debugging\evidence\n10\live-$Label-$stamp"
$runsDir  = "$Root\logs\runs"
New-Item -ItemType Directory -Force -Path "$Root\third_party\ai_agent_debugging\logs\harness", "$Root\third_party\ai_agent_debugging\logs\app", $shotDir, $cacheDir | Out-Null
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
Set-Content -LiteralPath $log -Value '' -Encoding utf8
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$env:NEXA_ANSWER_CACHE_DIR = $cacheDir
$result = 'not measured'
try {
  $conv = Get-Content -LiteralPath "$Root\qa\tests\prompts\ACCEPTANCE-CONVERSATION-HOME-v1.json" -Raw -Encoding UTF8 | ConvertFrom-Json
  $prompt = $conv.prompt
  if ($Label -eq 'cold') { Get-ChildItem -LiteralPath $cacheDir -File -ErrorAction SilentlyContinue | Remove-Item -Force; Log "cold: the answer cache $cacheDir emptied" }
  else { Log "warm: the answer cache $cacheDir holds $((Get-ChildItem -LiteralPath $cacheDir -File | Measure-Object).Count) answer(s)" }
  $runsBefore = @(Get-ChildItem -LiteralPath $runsDir -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.Name })
  Log "label: $Label | prompt: $prompt | window ${ResX}x${ResY}"
  $args = @("`"$Proj`"", '-game', '-windowed', "-resx=$ResX", "-resy=$ResY", '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
            "-NexaSay=`"$prompt`"", "-NexaConversation=`"Make the first floor 50 cm taller.`"", "-NexaUiShot=`"$shotDir`"", "-abslog=`"$gameLog`"")
  $p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $args -PassThru -WindowStyle Minimized
  Log "started pid $($p.Id)"
  $deadline = (Get-Date).AddSeconds($WatchdogSeconds)
  while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 }
  if (-not $p.HasExited) { Log 'watchdog: stopping the Studio'; Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; $result = 'watchdog' }
  else { Log "the Studio exited with code $($p.ExitCode)"; $result = 'exited' }
  Start-Sleep -Seconds 2
  Get-Process -Name 'llama-server' -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue; Log "stopped a model runtime left behind (pid $($_.Id))" }
  $runNew = @(Get-ChildItem -LiteralPath $runsDir -Directory -ErrorAction SilentlyContinue | Where-Object { $runsBefore -notcontains $_.Name } | Sort-Object Name | Select-Object -Last 1)
  $runArg = if ($runNew.Count -gt 0) { $runNew[0].FullName } else { '' }
  Log "run folder: $(if ($runArg) { $runArg } else { 'none written' })"
  if (Test-Path -LiteralPath $gameLog) {
    $text = Get-Content -LiteralPath $gameLog -Raw -Encoding UTF8
    foreach ($pat in @('NexaAck: [^\r\n]*', 'NexaModel: [^\r\n]*', 'Answer from cache[^\r\n]*', 'The model runtime is ready[^\r\n]*', 'NexaMilestone: [^\r\n]*', 'NexaRefine: [^\r\n]*',
                       'NexaBuild: [^\r\n]*', 'NexaWorld: [^\r\n]*', 'NexaChange: [^\r\n]*', 'NexaSelect: [^\r\n]*', 'NexaConversation: step [^\r\n]*', 'Fatal error[^\r\n]*', 'Assertion failed[^\r\n]*')) {
      foreach ($m in [regex]::Matches($text, $pat)) { Log "log: $($m.Value.Substring(0, [math]::Min(220, $m.Value.Length)))" }
    }
    $measureArgs = @('-I', "`"$Root\qa\tools\measure-run.py`"", "`"$gameLog`"", '--label', $Label, '--out', "`"$evidence`"")
    if ($runArg) { $measureArgs += @('--runs', "`"$runArg`"") }
    $m = Start-Process -FilePath 'python' -ArgumentList $measureArgs -NoNewWindow -PassThru -Wait -RedirectStandardOutput "$evidence.measure.txt"
    Log "measure-run.py exit $($m.ExitCode) -> $evidence"
    if (Test-Path -LiteralPath "$evidence\MEASURE.md") { Get-Content -LiteralPath "$evidence\MEASURE.md" -Encoding UTF8 | Select-Object -First 20 | ForEach-Object { Log "measure: $_" } }
  }
} catch { Log "HARNESS ERROR: $_" } finally {
  Log "STAGE END: $result | $gameLog | $evidence"
  Set-Content -LiteralPath $marker -Value "$result | $Label | $gameLog | $evidence | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
}
