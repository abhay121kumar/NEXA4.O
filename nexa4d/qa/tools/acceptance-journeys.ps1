# The live acceptance journeys (the owner's item 11 of 2026-11-07): the real NEXA application, started as the owner starts
# it (UnrealEditor -game, the Studio built from this source), is given a request and then every input of a journey, one
# after another, through the command bar and the controls; it photographs every step and logs what it did; then
# qa/tools/judge-acceptance.py decides from the log and the pictures whether each step did what the owner requires.
# Nothing is "done" until every journey passes here (mistake 196).
#
# The journeys are data: qa/tests/prompts/ACCEPTANCE-JOURNEYS-v1.json. A journey marked "live" asks the local model with
# the answer cache off; "kept" uses the answers kept on this machine or a saved understanding. Each journey runs at the
# owner's window (1200x572 asked) and at 1920x1080; the sizes the app really drew are read from its log.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\acceptance-journeys.ps1 [-Only id,id] [-Sizes 1200x572,1920x1080] [-LiveOnce]
#
# -LiveOnce: a live journey asks the model at the first size only; the second size takes the answer that run kept (the
# model takes about 25 minutes per answer on this machine). Results: docs/results/acceptance/journeys-<stamp>/ with
# SUMMARY.md and one result-<journey>-<size>.json per run; marker acceptance-journeys.done there and in
# third_party/ai_agent_debugging/logs/harness, written in finally.
param([string]$Only = '', [string]$Sizes = '1200x572,1920x1080', [switch]$LiveOnce, [string]$Spec = '')
$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$UE = 'E:\dekstop application\software\UE_5.8'
$Proj = "$N4\frontend\studio\NexaStudio.uproject"
$Py = 'D:\personal project\NEXA-4\.tools\python-embed\python.exe'
if (-not $Spec) { $Spec = "$N4\qa\tests\prompts\ACCEPTANCE-JOURNEYS-v1.json" }
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Out = "$N4\docs\results\acceptance\journeys-$stamp"
$HarnessMark = "$N4\third_party\ai_agent_debugging\logs\harness\acceptance-journeys.done"
New-Item -ItemType Directory -Force -Path $Out, "$N4\third_party\ai_agent_debugging\logs\app", "$N4\third_party\ai_agent_debugging\logs\harness", "$N4\builds\ue\tmp" | Out-Null
if (Test-Path -LiteralPath $HarnessMark) { Remove-Item -LiteralPath $HarnessMark -Force }
$Log = "$Out\acceptance.log"
$host.UI.RawUI.WindowTitle = 'NEXA live acceptance journeys'
function Say([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $Log -Value $line -Encoding utf8 }
# Unreal writes nothing on C: (the drive rule): caches, temp and profile under builds\ue
${env:UE-LocalDataCachePath} = "$N4\builds\ue\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$N4\builds\ue\tmp"; $env:TEMP = "$N4\builds\ue\tmp"
$env:LOCALAPPDATA = "$N4\builds\ue\profile\LocalAppData"; $env:APPDATA = "$N4\builds\ue\profile\AppData"
# a run's adds and taught phrases are not the owner's
$env:NEXA_LEARNING_RECORD = 'off'
$env:NEXA_TAUGHT_WORDS = "$Out\taught-words.json"
$rows = @()
try {
  $journeys = (Get-Content -LiteralPath $Spec -Raw -Encoding UTF8 | ConvertFrom-Json).journeys
  $wanted = @($Only -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
  $sizeList = @($Sizes -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
  Say "spec: $Spec; journeys: $(@($journeys | ForEach-Object { $_.id }) -join ', '); sizes: $($sizeList -join ', ')"
  foreach ($j in $journeys) {
    if ($wanted.Count -gt 0 -and $wanted -notcontains $j.id) { continue }
    $steps = @($j.steps | ForEach-Object { $_.do })
    $first = $true
    foreach ($size in $sizeList) {
      $w, $h = $size -split 'x'
      $label = "accept-$($j.id)-$size"
      $runStamp = Get-Date -Format 'yyyyMMdd-HHmmss'
      $shots = "$N4\third_party\ai_agent_debugging\pictures\live-verify\$label-$runStamp"
      $gameLog = "$N4\third_party\ai_agent_debugging\logs\app\$label-$runStamp.log"
      New-Item -ItemType Directory -Force -Path $shots | Out-Null
      $live = $j.model -eq 'live' -and ($first -or -not $LiveOnce)
      if ($live) { $env:NEXA_ANSWER_CACHE = 'off' } else { Remove-Item Env:NEXA_ANSWER_CACHE -ErrorAction SilentlyContinue }
      $argv = @("`"$Proj`"", '-game', '-windowed', "-resx=$w", "-resy=$h", '-ForceRes', '-RenderOffScreen', '-nosplash', '-unattended',
                "-NexaUiShot=`"$shots`"", "-abslog=`"$gameLog`"")
      if ($j.model -ne 'live') { $argv += '-NexaNoModel' }
      if ($j.understanding) { $argv += "-NexaUnderstanding=`"$N4\$($j.understanding)`"" } else { $argv += "-NexaSay=`"$($j.prompt)`"" }
      if ($steps.Count -gt 0) { $argv += "-NexaConversation=`"$($steps -join '|')`"" }
      if ($j.wait_shots) { $argv += "-NexaWaitShots=$($j.wait_shots)" }
      if ($j.wait_say) { $argv += "-NexaWaitSay=`"$($j.wait_say)`""; $argv += "-NexaWaitSayAfter=90" }
      $watch = if ($j.watchdog_seconds) { [int]$j.watchdog_seconds } else { 900 }
      if (-not $live -and $j.model -eq 'live') { $watch = 900 }
      Say "$label : starting ($(if ($live) { 'LIVE model, answer cache off' } else { 'kept answers / saved understanding, no model' })), watchdog $watch s"
      $p = Start-Process -FilePath "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $argv -PassThru -WindowStyle Minimized
      $deadline = (Get-Date).AddSeconds($watch)
      while (-not $p.HasExited -and (Get-Date) -lt $deadline) { Start-Sleep -Seconds 5 }
      $timedOut = -not $p.HasExited
      if ($timedOut) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Get-Process -Name 'llama-server' -ErrorAction SilentlyContinue | Stop-Process -Force }
      $drawn = (Select-String -LiteralPath $gameLog -Pattern 'Screenshot "conversation-0" taken with size: (\d+) x (\d+)' -ErrorAction SilentlyContinue | Select-Object -First 1)
      $drawnSize = if ($drawn) { "$($drawn.Matches[0].Groups[1].Value)x$($drawn.Matches[0].Groups[2].Value)" } else { 'no picture' }
      $cache = (Select-String -LiteralPath $gameLog -Pattern 'NexaCacheSummary: (.*)' -ErrorAction SilentlyContinue | Select-Object -Last 1)
      Say "$label : ended$(if ($timedOut) { ' by the watchdog' }); pictures drawn at $drawnSize; $(if ($cache) { $cache.Matches[0].Groups[1].Value } else { 'no cache summary' })"
      $result = "$Out\result-$($j.id)-$size.json"
      # the run's kind goes to the judge: a kept answer comes at once, so there is no wait to judge in it
      $judgeOut = & $Py -I "$N4\qa\tools\judge-acceptance.py" $Spec $j.id $gameLog $shots $result $(if ($live) { 'live' } else { 'kept' }) 2>&1
      $judgeOut | ForEach-Object { Add-Content -LiteralPath "$Out\judge-$($j.id)-$size.txt" -Value "$_" -Encoding utf8 }
      $verdict = ($judgeOut | Select-Object -Last 1)
      Say "$label : $verdict"
      $rows += [pscustomobject]@{ Journey = $j.id; Size = $size; Drawn = $drawnSize; Live = $live; Verdict = "$verdict"; Log = $gameLog; Pictures = $shots; TimedOut = $timedOut }
      $first = $false
    }
  }
} catch {
  Say "STOPPED: $_"
} finally {
  Remove-Item Env:NEXA_ANSWER_CACHE -ErrorAction SilentlyContinue
  $passed = $rows.Count -gt 0 -and -not ($rows | Where-Object { $_.Verdict -notlike 'PASSED*' })
  $md = @("# Live acceptance journeys ${stamp}: $(if ($passed) { 'PASSED' } else { 'FAILED' })", '', "Spec: ``$Spec``", '',
          '| journey | asked size | drawn | model | verdict | app log | pictures |', '|---|---|---|---|---|---|---|')
  foreach ($r in $rows) { $md += "| $($r.Journey) | $($r.Size) | $($r.Drawn) | $(if ($r.Live) { 'live' } else { 'kept' }) | $($r.Verdict)$(if ($r.TimedOut) { ' (watchdog)' }) | ``$($r.Log)`` | ``$($r.Pictures)`` |" }
  Set-Content -LiteralPath "$Out\SUMMARY.md" -Value $md -Encoding utf8
  $line = "$(if ($passed) { 'PASSED' } else { 'FAILED' }) | $Out | $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"
  Set-Content -LiteralPath "$Out\acceptance-journeys.done" -Value $line -Encoding utf8
  Set-Content -LiteralPath $HarnessMark -Value $line -Encoding utf8
  Say "done: $line"
}
