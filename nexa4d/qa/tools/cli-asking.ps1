# ASK-NOT-GUESS step 2 (ASK-NOT-GUESS-ENGINEERING-PLAN-2026-10-19.md): the frozen asking script through the CLI, on one
# standing home per frozen answer. All turns of a script run in ONE `nexa converse` process, so the question NEXA asks
# in one turn is answered by the next. What is judged is what the frozen script states: applied or not, what was asked
# (the converse record's "asked.needs"), and the words of the replies. The negative control runs in a fresh process.
# The record goes to -Out (default docs/results/asking/cli-asking-<stamp>) with a SHA256SUMS file.
# 2026-10-22: the owner's ruling of that day - never ask first; assume by a reason that is said, build, and let the next
# words change it - is script v2 (ACCEPTANCE-ASKING-HOME-v2.json), the default; v1 (the ask-first rule of 2026-10-19)
# can still be judged with -Script. A turn's "assumed" is judged against the converse record's "assumed_place.chose".
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\cli-asking.ps1 [-Out <dir>] [-Script <frozen json>]
param([string]$Out = '', [string]$Script = '')
$ErrorActionPreference = 'Continue'
$env:NEXA_LEARNING_RECORD = 'off'   # a script's adds never feed the ask decider's record (a person's do)
$env:NEXA_APPROVE_EVERY_PROPOSAL = '1'   # 2026-10-30: this script is about the change path; each proposal is approved as made (the old immediate change)
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Nexa = Join-Path $N4 'builds\windows-x64\release\bin\nexa.exe'
$Fixtures = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001'
$LiveFixtures = Join-Path $N4 'qa\tests\fixtures\live-variants-20261002'
$ScriptFile = if ($Script) { $Script } else { Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-ASKING-HOME-v2.json' }
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
if (-not $Out) { $Out = Join-Path $N4 "docs\results\asking\cli-asking-$stamp" }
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
$turns = @($frozen.turns)

function Converse([string]$Label, [string]$Understanding, [string[]]$Sentences) {
  $dir = Join-Path $Out $Label
  New-Item -ItemType Directory -Force -Path $dir | Out-Null
  $txt = Join-Path $dir 'converse.txt'
  $all = @('converse', $Understanding, $dir) + $Sentences
  $argLine = ($all | ForEach-Object { '"' + ($_ -replace '"', '\"') + '"' }) -join ' '
  $p = Start-Process -FilePath $Nexa -ArgumentList $argLine -NoNewWindow -PassThru -RedirectStandardOutput $txt -RedirectStandardError "$txt.err"
  $null = $p.Handle
  try { $p.PriorityClass = 'BelowNormal' } catch {}
  if (-not $p.WaitForExit(600000)) { $p.Kill(); return $null }
  $record = Join-Path $dir 'converse.json'
  if (-not (Test-Path -LiteralPath $record)) { return $null }
  return (Get-Content -LiteralPath $record -Raw -Encoding UTF8 | ConvertFrom-Json).turns
}

$rows = @(); $allPass = $true
function Row([string]$Answer, [string]$What, [bool]$Pass, [string]$Detail) {
  $script:rows += [pscustomobject]@{ Answer = $Answer; What = $What; Pass = $Pass; Detail = $Detail }
  if (-not $Pass) { $script:allPass = $false }
}

$answers = @(@('run1-20261001-0054', $Fixtures), @('run2-20261001-0113', $Fixtures), @('run3-20261001-0134', $Fixtures), @('owner-20260930-2328', $Fixtures),
             @('live1-20261002-0407', $LiveFixtures), @('live2-20261002-0525', $LiveFixtures))
foreach ($answer in $answers) {
  $run = $answer[0]
  $src = Join-Path $answer[1] "$run.json"
  $t = Converse "$run" $src @($turns | ForEach-Object { $_.say })
  if ($null -eq $t) { Row $run 'the conversation ran' $false 'no record (the process failed or timed out)'; continue }
  Row $run 'the home was built' ([bool]$t[0].applied) "$($t[0].pieces) pieces"
  for ($i = 0; $i -lt $turns.Count; $i++) {
    $turn = $t[1 + $i]; $exp = $turns[$i].expect; $what = "'$($turns[$i].say)'"
    if ($null -eq $turn) { Row $run $what $false 'no record of this turn'; continue }
    $ok = ($turn.applied -eq [bool]$exp.applied); $detail = "applied=$($turn.applied); $($turn.reply)"
    if ($null -ne $exp.asked) {
      $needs = if ($turn.PSObject.Properties['asked']) { [string]$turn.asked.needs } else { '' }
      $okAsk = ($needs -eq [string]$exp.asked)
      $ok = $ok -and $okAsk
      $detail += " | asked for '$needs' (expected '$($exp.asked)')"
    }
    if ($null -ne $exp.assumed) {
      $chose = if ($turn.PSObject.Properties['assumed_place']) { [string]$turn.assumed_place.chose } else { '' }
      $okAssumed = ($chose -eq [string]$exp.assumed)
      $ok = $ok -and $okAssumed
      $detail += " | assumed '$chose' (expected '$($exp.assumed)')"
    }
    foreach ($s in @($exp.said_contains)) { if ($s) { $has = $turn.reply.Contains($s); $ok = $ok -and $has; $detail += " | says '$s': $(if ($has) { 'yes' } else { 'NO' })" } }
    Row $run $what $ok $detail
  }
  foreach ($n in @($frozen.negative_controls)) {
    $tn = Converse "$run-control-nothing-asked" $src @($n.say)
    if ($null -eq $tn) { Row $run "control '$($n.say)' ($($n.when))" $false 'no record'; continue }
    $ok = (-not $tn[1].applied) -and $tn[1].reply.Contains($n.expect.reply_contains) -and ($tn[1].hash -eq $tn[0].hash)
    Row $run "control '$($n.say)' ($($n.when))" $ok "applied=$($tn[1].applied); hash $(if ($tn[1].hash -eq $tn[0].hash) { 'unchanged' } else { 'CHANGED' }); $($tn[1].reply)"
  }
}

$lines = @("# The frozen asking script through the CLI ($stamp)", '',
  "Script: ``$((Split-Path -Leaf $ScriptFile))`` [$($hash[1])].", '',
  'Each frozen answer is built, then the turns are said in one ``nexa converse`` process: what one turn leaves open (asked, or assumed) is settled by the next. No model, no Studio.', '',
  '| answer | what | pass | detail |', '|---|---|---|---|')
foreach ($r in $rows) { $lines += "| $($r.Answer) | $($r.What) | $(if ($r.Pass) { 'yes' } else { 'NO' }) | $(($r.Detail -replace '\|', '/') -replace '\r?\n', ' ') |" }
$passed = @($rows | Where-Object { $_.Pass }).Count
$lines += ''; $lines += "Passed: $passed of $($rows.Count)."
$lines | Set-Content -LiteralPath (Join-Path $Out 'SUMMARY.md') -Encoding utf8
$rows | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Out 'record.json') -Encoding utf8
Get-ChildItem -LiteralPath $Out -Recurse -File | Where-Object { $_.Name -ne 'SHA256SUMS' } | ForEach-Object {
  "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.FullName.Substring($Out.Length + 1).Replace('\', '/'))"
} | Set-Content -LiteralPath (Join-Path $Out 'SHA256SUMS') -Encoding utf8
"cli-asking: $passed of $($rows.Count) pass -> $Out"
if ($allPass) { exit 0 } else { exit 1 }
