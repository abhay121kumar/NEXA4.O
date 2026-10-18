# C1-W5-QA (programme plan 2026-09-29): the N7 acceptance - live conversations through the real app, scored and
# pictured. Each run is the frozen home prompt answered by the live local model (protocol v4, pack on), then the
# conversation's turns typed through the command-bar path one after another; the game mode photographs every step and
# saves the understanding beside each picture (understanding-<k>.json, k = 0 before the first sentence).
#
# Runs one after another (one model at a time on this machine). After each run its pictures, per-step understandings and
# app log are copied into -Out before the next run can overwrite anything, and the model's own answer (step 0) is scored
# by the frozen outcome evaluator. A SHA256SUMS file covers everything (C1-W5-DO).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\acceptance-live.ps1 [-Runs 3] [-Out <dir>]
#
# Writes <Out>\acceptance.done in a finally block, so a watcher is told the run ended however it ended.
param([int]$Runs = 3, [string]$Out = '')
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Harness = Join-Path $N4 'third_party\ai_agent_debugging\harness\verify-live-rooms.ps1'
$Marker = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness\live-verify.done'
$ScriptFile = Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-CONVERSATION-HOME-v1.json'
$Prompts = Join-Path $N4 'qa\tests\prompts\CATEGORY-LADDER-FROZEN-v2.json'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
if (-not $Out) { $Out = Join-Path $N4 "docs\results\cycle-1\week-5\acceptance-$stamp" }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$Done = Join-Path $Out 'acceptance.done'
$Log = Join-Path $Out 'acceptance.log'
$host.UI.RawUI.WindowTitle = 'NEXA N7 acceptance (live)'
function Say([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $Log -Value $line -Encoding utf8 }

$overall = 'FAILED'
try {
  $conv = Get-Content -LiteralPath $ScriptFile -Raw -Encoding UTF8 | ConvertFrom-Json
  $frozen = Get-Content -LiteralPath $Prompts -Raw -Encoding UTF8 | ConvertFrom-Json
  # not $home: PowerShell names are case-insensitive and $HOME is read-only
  $frozenHome = @($frozen.cases | Where-Object { $_.id -eq 'home' })[0]
  if ($conv.prompt -ne $frozenHome.prompt) { throw "the conversation's prompt is not the frozen home prompt: '$($conv.prompt)' vs '$($frozenHome.prompt)'" }
  $sentences = @($conv.turns | ForEach-Object { $_.say })
  # the frozen script is checked against its recorded hash (owner approval 2026-10-03); a changed script stops the run
  $hashFile = "$ScriptFile.sha256"
  if (Test-Path -LiteralPath $hashFile) {
    $recorded = ((Get-Content -LiteralPath $hashFile -Raw) -split '\s+')[0].ToLower()
    $actual = (Get-FileHash -LiteralPath $ScriptFile -Algorithm SHA256).Hash.ToLower()
    if ($recorded -ne $actual) { throw "the conversation script differs from the one the owner approved (hash $actual, recorded $recorded)" }
    Say "script hash verified: $($actual.Substring(0, 12))..."
  }
  Say "script: $ScriptFile (status: $($conv.status.Substring(0, [math]::Min(60, $conv.status.Length)))...)"
  Say "prompt: $($conv.prompt)"
  Say "turns : $($sentences -join ' | ')"
  $rows = @()
  for ($k = 1; $k -le $Runs; $k++) {
    if (Test-Path -LiteralPath $Marker) { Remove-Item -LiteralPath $Marker -Force }
    Say "run $k of $Runs : starting the live app (10 to 13 minutes for the model, then the conversation)"
    $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$Harness`"", '-Sentence', "`"$($conv.prompt)`"", '-Conversation', "`"$($sentences -join '|')`"", '-WatchdogSeconds', '1500')
    $p = Start-Process powershell -ArgumentList $argList -PassThru -NoNewWindow -RedirectStandardOutput (Join-Path $Out "run$k-harness.txt") -RedirectStandardError (Join-Path $Out "run$k-harness.err")
    $null = $p.Handle
    $p.WaitForExit()
    $mark = if (Test-Path -LiteralPath $Marker) { (Get-Content -LiteralPath $Marker -Raw -Encoding UTF8).Trim() } else { '' }
    Say "run $k : harness exit $($p.ExitCode); marker: $mark"
    $shotDir = if ($mark) { ($mark -split '\|')[2].Trim() } else { '' }
    $dest = Join-Path $Out "run$k"
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    if ($shotDir -and (Test-Path -LiteralPath $shotDir)) { Copy-Item -Path (Join-Path $shotDir '*') -Destination $dest -Recurse -Force }
    $appLog = @(Get-ChildItem -LiteralPath (Join-Path $N4 'third_party\ai_agent_debugging\logs\app') -Filter 'live-verify-*.log' | Sort-Object LastWriteTime -Descending)[0]
    if ($appLog) { Copy-Item -LiteralPath $appLog.FullName -Destination (Join-Path $dest 'app.log') -Force }
    $text = if (Test-Path -LiteralPath (Join-Path $dest 'app.log')) { Get-Content -LiteralPath (Join-Path $dest 'app.log') -Raw -Encoding UTF8 } else { '' }
    $steps = @([regex]::Matches($text, 'NexaConversation: step (\d+) settled \([^)]*\) - ([^\r\n]*)') | ForEach-Object { "step $($_.Groups[1].Value): $($_.Groups[2].Value.Substring(0, [math]::Min(120, $_.Groups[2].Value.Length)))" })
    $said = @([regex]::Matches($text, 'NexaConversation: step (\d+) said "([^"]*)" -> ([^\r\n]*)') | ForEach-Object { "said $($_.Groups[1].Value): $($_.Groups[3].Value.Substring(0, [math]::Min(160, $_.Groups[3].Value.Length)))" })
    $first = Join-Path $dest 'understanding-0.json'
    $score = 'no step-0 understanding saved'
    if (Test-Path -LiteralPath $first) {
      & python (Join-Path $N4 'qa\tools\evaluate-outcome.py') $first --case home --prompts $Prompts --out (Join-Path $dest 'outcome.json') | Out-File -LiteralPath (Join-Path $dest 'outcome.txt') -Encoding utf8
      $score = ((Get-Content -LiteralPath (Join-Path $dest 'outcome.txt') -Encoding UTF8) | Select-Object -Last 1)
    }
    $pictures = @(Get-ChildItem -LiteralPath $dest -Filter 'conversation-*.png' -ErrorAction SilentlyContinue).Count
    $rows += [pscustomobject]@{ Run = $k; Pictures = $pictures; Steps = $steps; Said = $said; Score = $score }
    Say "run $k : $pictures conversation picture(s); $($steps.Count) step(s) settled; frozen evaluator: $score"
  }
  $md = @("# N7 acceptance, live: $stamp", '', "Script: ``qa/tests/prompts/ACCEPTANCE-CONVERSATION-HOME-v1.json`` - $($conv.status)", '',
          "Prompt (frozen): $($conv.prompt)", '', "Turns: $($sentences -join ' | ')", '')
  foreach ($r in $rows) {
    $md += "## Run $($r.Run)"; $md += ''
    $md += "- frozen evaluator on the model's own answer (step 0): $($r.Score)"
    $md += "- conversation pictures: $($r.Pictures) (``run$($r.Run)/conversation-<k>.png``; read each one)"
    foreach ($s in $r.Steps) { $md += "- $s" }
    foreach ($s in $r.Said) { $md += "- $s" }
    $md += ''
  }
  $md += 'Judged by a person reading every picture: see the N7 record. This file only lists what the log and the evaluator say.'
  Set-Content -LiteralPath (Join-Path $Out 'SUMMARY.md') -Value ($md -join "`n") -Encoding utf8
  $overall = 'RAN'
} catch {
  Say "ACCEPTANCE ERROR: $_"
} finally {
  # the last log line first, then the hashes, so the hash list covers the log as it stays (2026-10-02: the first round
  # hashed the log before its STATUS line was written, and the log no longer matched)
  Say "STATUS: $overall - $Out"
  Get-ChildItem -LiteralPath $Out -File -Recurse | Where-Object { $_.Name -ne 'SHA256SUMS' -and $_.Name -ne 'acceptance.done' } | Sort-Object FullName |
    ForEach-Object { "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.FullName.Substring($Out.Length + 1).Replace('\', '/'))" } |
    Set-Content -LiteralPath (Join-Path $Out 'SHA256SUMS') -Encoding utf8
  Set-Content -LiteralPath $Done -Value "$overall | $stamp | $Out" -Encoding utf8
}
