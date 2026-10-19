# N9 (N9-ENGINEERING-PLAN-2026-10-18.md, step 5): the frozen timeline script through the CLI, on each frozen answer.
#
# No model and no Studio. Each frozen answer is built by `nexa timeline` exactly as the Studio builds it (the same plan,
# the same synthesiser, the same construction schedule); the first run reads the stages, the second asks what stands at
# 0, at the start and the middle of every stage, at the end and at 0 again, and a third run must print the same RECORD
# line (deterministic). What is judged is what the frozen script states (ACCEPTANCE-TIMELINE-HOME-v1.json). The record
# goes to -Out (default docs/results/n9/cli-timeline-<stamp>) with a SHA256SUMS file.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\cli-timeline.ps1 [-Out <dir>]
param([string]$Out = '')
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Nexa = Join-Path $N4 'builds\windows-x64\release\bin\nexa.exe'
$Fixtures = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001'
$LiveFixtures = Join-Path $N4 'qa\tests\fixtures\live-variants-20261002'
$ScriptFile = Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-TIMELINE-HOME-v1.json'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
if (-not $Out) { $Out = Join-Path $N4 "docs\results\n9\cli-timeline-$stamp" }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
if (-not (Test-Path -LiteralPath $Nexa)) { "nexa.exe not found at $Nexa - build first"; exit 1 }

function HashStatus([string]$File) {
  $hashFile = "$File.sha256"
  if (-not (Test-Path -LiteralPath $hashFile)) { return @($false, 'no recorded hash') }
  $recorded = ((Get-Content -LiteralPath $hashFile -Raw) -split '\s+')[0].ToLower()
  $actual = (Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash.ToLower()
  if ($recorded -eq $actual) { return @($true, "hash verified: $($actual.Substring(0, 12))...") }
  return @($false, 'HASH MISMATCH: the script differs from the approved one')
}
$frozen = Get-Content -LiteralPath $ScriptFile -Raw -Encoding UTF8 | ConvertFrom-Json
$hash = HashStatus $ScriptFile
if (-not $hash[0]) { "The frozen script did not verify: $($hash[1]). Nothing was judged."; exit 3 }

function Timeline([string]$Label, [string]$Understanding, [string[]]$Times) {
  $txt = Join-Path $Out "$Label.txt"
  $all = @('timeline', $Understanding) + $Times
  $argLine = ($all | ForEach-Object { '"' + $_ + '"' }) -join ' '
  $p = Start-Process -FilePath $Nexa -ArgumentList $argLine -NoNewWindow -PassThru -RedirectStandardOutput $txt -RedirectStandardError "$txt.err"
  $null = $p.Handle
  try { $p.PriorityClass = 'BelowNormal' } catch {}
  if (-not $p.WaitForExit(600000)) { $p.Kill(); return $null }
  $lines = @(Get-Content -LiteralPath $txt -Encoding UTF8)
  $stages = @(); $at = @(); $record = $null; $hashLine = ''
  foreach ($l in $lines) {
    if ($l -match '^STAGE (\d+) \| (.+?) \| ([\d.]+) s to ([\d.]+) s \| (\d+) pieces$') { $stages += [pscustomobject]@{ Index = [int]$Matches[1]; Name = $Matches[2]; Start = [double]$Matches[3]; End = [double]$Matches[4]; Pieces = [int]$Matches[5] } }
    elseif ($l -match '^AT ([\d.]+) s \| (.*?) \| (\d+) of (\d+) pieces stand, (\d+) rising$') { $at += [pscustomobject]@{ T = [double]$Matches[1]; Stage = $Matches[2]; Standing = [int]$Matches[3]; Drawn = [int]$Matches[4]; Rising = [int]$Matches[5] } }
    elseif ($l -match '^RECORD (.*)$') { $record = $Matches[1] }
    elseif ($l -match '^Hash ') { $hashLine = $l }
  }
  return [pscustomobject]@{ Exit = $p.ExitCode; Stages = $stages; At = $at; Record = $record; HashLine = $hashLine; Lines = $lines }
}

$rows = @(); $allPass = $true
function Row([string]$Answer, [string]$What, [bool]$Pass, [string]$Detail) {
  $script:rows += [pscustomobject]@{ Answer = $Answer; What = $What; Pass = $Pass; Detail = $Detail }
  if (-not $Pass) { $script:allPass = $false }
}
$inv = [System.Globalization.CultureInfo]::InvariantCulture
$answers = @(@('run1-20261001-0054', $Fixtures), @('run2-20261001-0113', $Fixtures), @('run3-20261001-0134', $Fixtures), @('owner-20260930-2328', $Fixtures),
             @('live1-20261002-0407', $LiveFixtures), @('live2-20261002-0525', $LiveFixtures))
foreach ($answer in $answers) {
  $run = $answer[0]
  $src = Join-Path $answer[1] "$run.json"
  $first = Timeline "$run-stages" $src @()
  if ($null -eq $first) { Row $run 'nexa timeline ran' $false 'no output (the process failed or timed out)'; continue }
  $duration = if ($first.Stages.Count -gt 0) { $first.Stages[-1].End } else { 0.0 }
  Row $run 'has a story over time' (($first.Exit -eq 0) -and ($first.Stages.Count -ge 6) -and ($duration -gt 5.0)) "exit $($first.Exit); $($first.Stages.Count) stages; $duration s; $(($first.Stages | ForEach-Object { $_.Name }) -join ' > ')"
  # the required states, in order, by their words
  $pos = -1; $orderOk = $true; $missing = @()
  foreach ($req in $frozen.required_states_in_order) {
    $found = -1
    for ($i = $pos + 1; $i -lt $first.Stages.Count; $i++) {
      $name = $first.Stages[$i].Name.ToLower(); $all = $true
      foreach ($w in $req.name_has_words) { if (-not $name.Contains($w.ToLower())) { $all = $false } }
      if ($all) { $found = $i; break }
    }
    if ($found -lt 0) { $orderOk = $false; $missing += $req.state } else { $pos = $found }
  }
  $orderDetail = if ($orderOk) { 'site, foundation, ground floor, first floor, roof, openings and finish - each after the one before' } else { "not found in order: $($missing -join ', ')" }
  Row $run 'the required states, in order' $orderOk $orderDetail
  Row $run 'every stage but the site has pieces' ([bool](@($first.Stages | Where-Object { $_.Index -gt 0 -and $_.Pieces -lt 1 }).Count -eq 0)) (($first.Stages | ForEach-Object { "$($_.Name)=$($_.Pieces)" }) -join ', ')
  # the times: 0, every start, every middle, the end, then 0 again
  $times = @('0')
  foreach ($s in $first.Stages) { $times += $s.Start.ToString('0.###', $inv); $times += (($s.Start + $s.End) / 2.0).ToString('0.###', $inv) }
  $times += $duration.ToString('0.###', $inv); $times += '0'
  $second = Timeline "$run-times" $src $times
  if ($null -eq $second -or $second.At.Count -ne $times.Count) { Row $run 'what stands at each time' $false "expected $($times.Count) AT lines, got $(if ($second) { $second.At.Count } else { 'none' })"; continue }
  $a0 = $second.At[0]; $aEnd = $second.At[$second.At.Count - 2]; $aBack = $second.At[-1]
  Row $run 'nothing stands at the start' (($a0.Standing -eq 0) -and ($a0.Rising -eq 0)) "AT 0: $($a0.Standing) standing, $($a0.Rising) rising, stage '$($a0.Stage)'"
  Row $run 'everything stands at the end' (($aEnd.Standing -eq $aEnd.Drawn) -and ($aEnd.Rising -eq 0) -and ($aEnd.Drawn -gt 0)) "AT $($aEnd.T): $($aEnd.Standing) of $($aEnd.Drawn) standing, $($aEnd.Rising) rising"
  $mono = $true; $prev = -1
  for ($i = 0; $i -lt $second.At.Count - 1; $i++) { if ($second.At[$i].Standing -lt $prev) { $mono = $false }; $prev = $second.At[$i].Standing }
  Row $run 'standing never decreases, and 0 again gives 0' ($mono -and ($aBack.Standing -eq 0) -and ($aBack.Rising -eq 0)) (($second.At | ForEach-Object { "$($_.T)s=$($_.Standing)+$($_.Rising)" }) -join ' ')
  Row $run 'reading time changes nothing' ($second.HashLine -like '*the same*') $second.HashLine
  $third = Timeline "$run-again" $src $times
  $same = ($null -ne $third) -and ($null -ne $second.Record) -and ($third.Record -eq $second.Record)
  $sameDetail = if ($same) { 'the same RECORD line twice' } else { 'the RECORD lines differ' }
  Row $run 'deterministic' $same $sameDetail
}

$lines = @("# The frozen timeline script through the CLI ($stamp)", '',
  "Script: ``qa/tests/prompts/ACCEPTANCE-TIMELINE-HOME-v1.json`` [$($hash[1])].", '',
  'Each frozen answer is built by ``nexa timeline`` the way the Studio builds it; the stages are read, then what stands at 0, at the start and the middle of every stage, at the end and at 0 again; a third run must print the same record. No model, no Studio.', '',
  '| answer | what | pass | detail |', '|---|---|---|---|')
foreach ($r in $rows) { $lines += "| $($r.Answer) | $($r.What) | $(if ($r.Pass) { 'yes' } else { 'NO' }) | $(($r.Detail -replace '\|', '/') -replace '\r?\n', ' ') |" }
$passed = @($rows | Where-Object { $_.Pass }).Count
$lines += ''; $lines += "Passed: $passed of $($rows.Count)."
$lines | Set-Content -LiteralPath (Join-Path $Out 'SUMMARY.md') -Encoding utf8
$rows | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Out 'record.json') -Encoding utf8
Get-ChildItem -LiteralPath $Out -Recurse -File | Where-Object { $_.Name -ne 'SHA256SUMS' } | ForEach-Object {
  "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.FullName.Substring($Out.Length + 1).Replace('\', '/'))"
} | Set-Content -LiteralPath (Join-Path $Out 'SHA256SUMS') -Encoding utf8
"cli-timeline: $passed of $($rows.Count) pass -> $Out"
if ($allPass) { exit 0 } else { exit 1 }
