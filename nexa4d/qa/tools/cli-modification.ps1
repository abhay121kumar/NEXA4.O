# N8 (N8-ENGINEERING-PLAN-2026-10-03.md, steps 3 and 6): the frozen modification script through the CLI, on one
# standing home.
#
# No model and no Studio. Each frozen answer (the four Week-0 answers in qa/tests/fixtures/baseline-v4-20261001 and the
# two live answers of 2026-10-02 in qa/tests/fixtures/live-variants-20261002) is built, the turns of the frozen N7
# conversation are said (the modification script starts from there), then the modification turns - all in ONE
# `nexa converse` process, so a change reaches the home as a difference and "take that back" undoes it through the
# world's own log. The two negative controls each run in a fresh process: "50 metres taller" after the N7 turns, and
# "take that back" on the home as first built. What is judged is what the frozen script states: applied or not, the
# world's content hash before and after (taken back = exactly the world before turn 1, ids included; put back = exactly
# the world after it), and the words of the replies. The record goes to -Out (default docs/results/n8/cli-modification-
# <stamp>) with a SHA256SUMS file.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\cli-modification.ps1 [-Out <dir>]
param([string]$Out = '')
$ErrorActionPreference = 'Continue'
$env:NEXA_LEARNING_RECORD = 'off'   # a script's adds never feed the ask decider's record (a person's do)
$env:NEXA_APPROVE_EVERY_PROPOSAL = '1'   # 2026-10-30: this script is about the change path; each proposal is approved as made (the old immediate change)
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Nexa = Join-Path $N4 'builds\windows-x64\release\bin\nexa.exe'
$Fixtures = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001'
$LiveFixtures = Join-Path $N4 'qa\tests\fixtures\live-variants-20261002'
$ScriptFile = Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-MODIFICATION-HOME-v1.json'
$ConversationFile = Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-CONVERSATION-HOME-v1.json'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
if (-not $Out) { $Out = Join-Path $N4 "docs\results\n8\cli-modification-$stamp" }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
if (-not (Test-Path -LiteralPath $Nexa)) { "nexa.exe not found at $Nexa - build first"; exit 1 }

# both frozen scripts are checked against their recorded hashes: a changed script says so and is not judged
function HashStatus([string]$File) {
  $hashFile = "$File.sha256"
  if (-not (Test-Path -LiteralPath $hashFile)) { return @($false, 'no recorded hash') }
  $recorded = ((Get-Content -LiteralPath $hashFile -Raw) -split '\s+')[0].ToLower()
  $actual = (Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash.ToLower()
  if ($recorded -eq $actual) { return @($true, "hash verified: $($actual.Substring(0, 12))...") }
  return @($false, 'HASH MISMATCH: the script differs from the approved one')
}
$mod = Get-Content -LiteralPath $ScriptFile -Raw -Encoding UTF8 | ConvertFrom-Json
$conv = Get-Content -LiteralPath $ConversationFile -Raw -Encoding UTF8 | ConvertFrom-Json
$modHash = HashStatus $ScriptFile; $convHash = HashStatus $ConversationFile
if (-not $modHash[0] -or -not $convHash[0]) { "The frozen scripts did not verify: modification $($modHash[1]); conversation $($convHash[1]). Nothing was judged."; exit 3 }
$n7Turns = @($conv.turns | ForEach-Object { $_.say })
$modTurns = @($mod.turns)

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
  $said = $n7Turns + @($modTurns | ForEach-Object { $_.say })
  $t = Converse "$run" $src $said
  if ($null -eq $t) { Row $run 'the conversation ran' $false 'no record (the process failed or timed out)'; continue }
  $k = $n7Turns.Count   # turns[0] is the build; turns[1..k] the N7 turns; the modification turns follow
  Row $run 'the home and the N7 turns were built' ([bool](@($t[0..$k] | Where-Object { -not $_.applied }).Count -eq 0)) "$($t[$k].pieces) pieces after the N7 turns"
  $before = $t[$k].hash
  for ($i = 0; $i -lt $modTurns.Count; $i++) {
    $turn = $t[$k + 1 + $i]; $exp = $modTurns[$i].expect; $what = "'$($modTurns[$i].say)'"
    if ($null -eq $turn) { Row $run $what $false 'no record of this turn'; continue }
    $ok = ($turn.applied -eq [bool]$exp.applied); $detail = "applied=$($turn.applied); $($turn.reply)"
    if ($exp.world_hash_equals_before_turn_1) { $ok = $ok -and ($turn.hash -eq $before); $detail += " | hash $(if ($turn.hash -eq $before) { 'equals' } else { 'DIFFERS FROM' }) the world before turn 1" }
    if ($exp.world_hash_equals_after_turn_1) { $after1 = $t[$k + 1].hash; $ok = $ok -and ($turn.hash -eq $after1); $detail += " | hash $(if ($turn.hash -eq $after1) { 'equals' } else { 'DIFFERS FROM' }) the world after turn 1" }
    if ($exp.said_contains) { $has = $turn.reply.Contains($exp.said_contains); $ok = $ok -and $has; $detail += " | says '$($exp.said_contains)': $(if ($has) { 'yes' } else { 'NO' })" }
    if ($exp.said) {
      # the frozen expectation, in its own words: "names the first-floor walls and the roof, and ends: Nothing else."
      # Since 2026-10-28 the reply is the outcome contract (Requested / Assumed / Verified / Now) and the change's words,
      # "... Nothing else.", stand inside its Verified block, checked piece by piece; the reply ends with the Now line.
      $names = $turn.reply.Contains('the Walls on the First Floor') -and $turn.reply.Contains('the Roof')
      $ends = $turn.reply.Contains('Nothing else')
      $ok = $ok -and $names -and $ends
      $detail += " | names the first floor's walls and the roof: $(if ($names) { 'yes' } else { 'NO' }); says 'Nothing else': $(if ($ends) { 'yes' } else { 'NO' })"
    }
    Row $run $what $ok $detail
  }
  # negative control 1: a size NEXA would not build, after the N7 turns: refused, in words, and the world unchanged
  $neg = @($mod.negative_controls | Where-Object { -not $_.when })
  foreach ($n in $neg) {
    $tn = Converse "$run-control-$(([array]::IndexOf($mod.negative_controls, $n)))" $src ($n7Turns + @($n.say))
    if ($null -eq $tn) { Row $run "control '$($n.say)'" $false 'no record'; continue }
    $last = $tn[$k + 1]
    $ok = (-not $last.applied) -and $last.reply.Contains($n.expect.reply_contains) -and ($last.hash -eq $tn[$k].hash)
    Row $run "control '$($n.say)'" $ok "applied=$($last.applied); hash $(if ($last.hash -eq $tn[$k].hash) { 'unchanged' } else { 'CHANGED' }); $($last.reply)"
  }
  # negative control 2: "take that back" with nothing changed yet, on the home as first built
  foreach ($n in @($mod.negative_controls | Where-Object { $_.when })) {
    $tn = Converse "$run-control-nothing-yet" $src @($n.say)
    if ($null -eq $tn) { Row $run "control '$($n.say)' ($($n.when))" $false 'no record'; continue }
    $ok = (-not $tn[1].applied) -and $tn[1].reply.Contains($n.expect.reply_contains) -and ($tn[1].hash -eq $tn[0].hash)
    Row $run "control '$($n.say)' ($($n.when))" $ok "applied=$($tn[1].applied); hash $(if ($tn[1].hash -eq $tn[0].hash) { 'unchanged' } else { 'CHANGED' }); $($tn[1].reply)"
  }
}

$lines = @("# The frozen modification script through the CLI ($stamp)", '',
  "Script: ``qa/tests/prompts/ACCEPTANCE-MODIFICATION-HOME-v1.json`` [$($modHash[1])], starting from ``ACCEPTANCE-CONVERSATION-HOME-v1.json`` [$($convHash[1])].", '',
  'Each frozen answer is built, the N7 turns are said, then the modification turns, all in one ``nexa converse`` process (a change reaches the home as a difference; "take that back" undoes it through the world''s own log). The two negative controls each run in a fresh process. No model, no Studio.', '',
  '| answer | what | pass | detail |', '|---|---|---|---|')
foreach ($r in $rows) { $lines += "| $($r.Answer) | $($r.What) | $(if ($r.Pass) { 'yes' } else { 'NO' }) | $(($r.Detail -replace '\|', '/') -replace '\r?\n', ' ') |" }
$passed = @($rows | Where-Object { $_.Pass }).Count
$lines += ''; $lines += "Passed: $passed of $($rows.Count)."
$lines | Set-Content -LiteralPath (Join-Path $Out 'SUMMARY.md') -Encoding utf8
$rows | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Out 'record.json') -Encoding utf8
Get-ChildItem -LiteralPath $Out -Recurse -File | Where-Object { $_.Name -ne 'SHA256SUMS' } | ForEach-Object {
  "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.FullName.Substring($Out.Length + 1).Replace('\', '/'))"
} | Set-Content -LiteralPath (Join-Path $Out 'SHA256SUMS') -Encoding utf8
"cli-modification: $passed of $($rows.Count) pass -> $Out"
if ($allPass) { exit 0 } else { exit 1 }
