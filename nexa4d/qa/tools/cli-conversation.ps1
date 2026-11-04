# C1-W5-BE (programme plan 2026-09-29): the whole N7 conversation on the frozen Week-0 answers, through the CLI.
#
# No model and no Studio: the frozen answers (the four Week-0 answers in qa/tests/fixtures/baseline-v4-20261001, and the
# two live answers of 2026-10-02 that NEXA could not build then, in qa/tests/fixtures/live-variants-20261002) are built
# as they are, then each turn of the acceptance conversation (qa/tests/prompts/ACCEPTANCE-CONVERSATION-HOME-v1.json) is said to `nexa amend`,
# which saves the amended understanding and builds its world. Every world is judged by the world evaluator
# (qa/tools/evaluate-world.py), and the first build's understanding by the frozen outcome evaluator. The record goes to
# -Out (default docs/results/cycle-1/week-5/cli-conversation-<stamp>) with a SHA256SUMS file.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\cli-conversation.ps1 [-Out <dir>] [-Python <python.exe>]
#
# The two evaluators need only Python's own library, so they run with the Python inside the repository on D: unless
# -Python (or NEXA_PYTHON) names another; never whatever "python" the PATH finds first (2026-10-30, checkpoint 9 of the
# owner's review: that was C:\Python313).
param([string]$Out = '', [string]$Python = '')
$ErrorActionPreference = 'Continue'
$env:NEXA_LEARNING_RECORD = 'off'   # a script's adds never feed the ask decider's record (a person's do)
$env:NEXA_APPROVE_EVERY_PROPOSAL = '1'   # 2026-10-30: this script is about the change path; each proposal is approved as made (the old immediate change)
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Py = if ($Python) { $Python } elseif ($env:NEXA_PYTHON) { $env:NEXA_PYTHON } else { 'D:\personal project\NEXA-4\.tools\python-embed\python.exe' }
if (-not (Test-Path -LiteralPath $Py)) { "Python not found at $Py - pass -Python"; exit 1 }
$Nexa = Join-Path $N4 'builds\windows-x64\release\bin\nexa.exe'
$Fixtures = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001'
$LiveFixtures = Join-Path $N4 'qa\tests\fixtures\live-variants-20261002'
$ScriptFile = Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-CONVERSATION-HOME-v1.json'
$Prompts = Join-Path $N4 'qa\tests\prompts\CATEGORY-LADDER-FROZEN-v2.json'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
if (-not $Out) { $Out = Join-Path $N4 "docs\results\cycle-1\week-5\cli-conversation-$stamp" }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
if (-not (Test-Path -LiteralPath $Nexa)) { "nexa.exe not found at $Nexa - build first"; exit 1 }
$conv = Get-Content -LiteralPath $ScriptFile -Raw -Encoding UTF8 | ConvertFrom-Json
$turns = @($conv.turns | ForEach-Object { $_.say })
$status = $conv.status
# the frozen script is checked against its recorded hash on every run (owner approval 2026-10-03): a changed script says so
$hashFile = "$ScriptFile.sha256"
if (Test-Path -LiteralPath $hashFile) {
  $recorded = ((Get-Content -LiteralPath $hashFile -Raw) -split '\s+')[0].ToLower()
  $actual = (Get-FileHash -LiteralPath $ScriptFile -Algorithm SHA256).Hash.ToLower()
  $status += if ($recorded -eq $actual) { " [hash verified: $($actual.Substring(0, 12))...]" } else { " [HASH MISMATCH: the script differs from the approved one]" }
}
$rows = @()

function Run([string]$Label, [string[]]$Arguments) {
  $txt = Join-Path $Out "$Label.txt"
  # each argument quoted, so a path or a sentence with spaces stays one argument
  $argLine = ($Arguments | ForEach-Object { '"' + ($_ -replace '"', '\"') + '"' }) -join ' '
  $p = Start-Process -FilePath $Nexa -ArgumentList $argLine -NoNewWindow -PassThru -RedirectStandardOutput $txt -RedirectStandardError "$txt.err"
  $null = $p.Handle
  try { $p.PriorityClass = 'BelowNormal' } catch {}
  if (-not $p.WaitForExit(300000)) { $p.Kill(); return [pscustomobject]@{ Exit = -1; Text = 'TIMEOUT' } }
  return [pscustomobject]@{ Exit = $p.ExitCode; Text = (Get-Content -LiteralPath $txt -Raw -Encoding UTF8) }
}
function Judge([string]$Understanding, [string]$World, [string]$Label) {
  $res = Join-Path $Out "$Label.world-eval.json"
  & $Py (Join-Path $N4 'qa\tools\evaluate-world.py') $Understanding $World --out $res | Out-Null
  if (-not (Test-Path -LiteralPath $res)) { return 'no world evaluation' }
  $j = Get-Content -LiteralPath $res -Raw -Encoding UTF8 | ConvertFrom-Json
  $fails = @($j.criteria | Where-Object { $_.pass -eq $false } | ForEach-Object { $_.name })
  $applicable = @($j.criteria | Where-Object { $null -ne $_.pass }).Count
  if ($fails.Count -eq 0) { return "world evaluator: $applicable of $applicable applicable criteria pass" } else { return "world evaluator FAILED: $($fails -join ', ')" }
}

$answers = @(@('run1-20261001-0054', $Fixtures), @('run2-20261001-0113', $Fixtures), @('run3-20261001-0134', $Fixtures), @('owner-20260930-2328', $Fixtures),
             @('live1-20261002-0407', $LiveFixtures), @('live2-20261002-0525', $LiveFixtures))
foreach ($answer in $answers) {
  $run = $answer[0]
  $src = Join-Path $answer[1] "$run.json"
  $w0 = Join-Path $Out "$run-0.world.json"
  $b = Run "$run-0-build" @('build', $src, $w0)
  $built0 = $b.Exit -eq 0   # nexa build and nexa amend exit 0 only when admission accepted and the world was written
  $outcome = Join-Path $Out "$run-0.outcome.json"
  & $Py (Join-Path $N4 'qa\tools\evaluate-outcome.py') $src --case home --prompts $Prompts --out $outcome | Out-Null
  # a world is judged against the understanding it was built from (NEXA's reasoning and completion included), which
  # nexa build writes beside it; the conversation then continues from that understanding, as the Studio does
  $u0 = "$w0.understanding.json"
  $rows += [pscustomobject]@{ Run = $run; Turn = 0; Said = '(the frozen answer, as it is)'; Exit = $b.Exit; Built = $built0; World = $(if (Test-Path -LiteralPath $u0) { Judge $u0 $w0 "$run-0" } else { 'no world written' }) }
  $cur = if (Test-Path -LiteralPath $u0) { $u0 } else { $src }
  for ($k = 0; $k -lt $turns.Count; $k++) {
    $n = $k + 1
    $next = Join-Path $Out "$run-$n.understanding.json"
    $wn = Join-Path $Out "$run-$n.world.json"
    $a = Run "$run-$n-amend" @('amend', $cur, $turns[$k], $next, $wn)
    $builtN = $a.Exit -eq 0
    $un = "$wn.understanding.json"
    $world = if ((Test-Path -LiteralPath $wn) -and (Test-Path -LiteralPath $un)) { Judge $un $wn "$run-$n" } else { 'no world written' }
    $rows += [pscustomobject]@{ Run = $run; Turn = $n; Said = $turns[$k]; Exit = $a.Exit; Built = $builtN; World = $world }
    if ($a.Exit -eq 0 -and (Test-Path -LiteralPath $un)) { $cur = $un } elseif ($a.Exit -eq 0 -and (Test-Path -LiteralPath $next)) { $cur = $next }
  }
}

$md = @("# C1-W5-BE: the N7 conversation through the CLI, $stamp", '',
        "Script: ``qa/tests/prompts/ACCEPTANCE-CONVERSATION-HOME-v1.json`` - status at the time of the run: $status", '',
        'Each frozen answer (the four Week-0 answers, and the two live answers of 2026-10-02 that NEXA could not build then) is built as it is (turn 0), then each turn is said to `nexa amend`, which saves the amended understanding and builds its world. No model, no Studio. Every world is judged by `qa/tools/evaluate-world.py`; turn 0 understandings by the frozen `qa/tools/evaluate-outcome.py`.', '',
        '| answer | turn | said | exit | built | world |', '|---|---|---|---|---|---|')
foreach ($r in $rows) { $md += "| $($r.Run) | $($r.Turn) | $($r.Said) | $($r.Exit) | $(if ($r.Built) { 'yes' } else { 'NO' }) | $($r.World) |" }
$allBuilt = @($rows | Where-Object { -not $_.Built }).Count -eq 0
# a world the evaluator fails fails the run (2026-10-31, finding A2 of the owner's checkpoint A: every world failed it from
# 27 Oct to 30 Oct while this script exited 0, so nothing that reads exit codes saw it)
$worldFails = @($rows | Where-Object { $_.World -like 'world evaluator FAILED*' }).Count
$md += ''; $md += "Every turn built: $(if ($allBuilt) { 'yes' } else { 'NO - see the rows marked NO and their .txt files' })."
$md += "Every world passed the world evaluator: $(if ($worldFails -eq 0) { 'yes' } else { "NO - $worldFails world(s) failed it" })."
Set-Content -LiteralPath (Join-Path $Out 'SUMMARY.md') -Value ($md -join "`n") -Encoding utf8
Get-ChildItem -LiteralPath $Out -File | Where-Object { $_.Name -ne 'SHA256SUMS' } | Sort-Object Name | ForEach-Object { "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.Name)" } | Set-Content -LiteralPath (Join-Path $Out 'SHA256SUMS') -Encoding utf8
"done: $Out"
if (-not $allBuilt) { exit 2 }
if ($worldFails -gt 0) { exit 3 }
exit 0
