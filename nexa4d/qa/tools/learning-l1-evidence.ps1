# The pre-N11 learning checkpoint L1, its evidence through the CLI (plan docs/roadmap/PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md
# section 6 step 7). Everything is written under -Out (default docs/results/learning/l1-<stamp>) with SHA256SUMS:
#
#   1. synthetic examples: the planner's own answers over a seeded grid, labelled solver_synthetic (mechanism only)
#   2. training WITHOUT synthetic data and with no person's examples: refused, with the reason (there is no evidence)
#   3. training WITH the synthetic data: a model, its manifest (splits by group) and report; the verdict must say that
#      independent learning evidence is pending
#   4. the person's record on this machine (builds/learning/layout-examples.jsonl), when one exists: trained on as well
#   5. a fresh home the model never saw: a frozen answer with rooms added by talking; the model proposes in shadow and in
#      use; the hard checks decide; saved and read back, the same plan and proposals
#   6. capture exercised on a scratch record (the format a person's review is written in) and deleted again: the agent
#      never writes owner_confirmed examples where training could read them
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\learning-l1-evidence.ps1 [-Out <dir>]
param([string]$Out = '')
$ErrorActionPreference = 'Continue'
$env:NEXA_LEARNING_RECORD = 'off'      # a script is not a person: no default record is written
$env:NEXA_APPROVE_EVERY_PROPOSAL = '1'  # 2026-10-30: its conversation builds rooms as before; each proposal is approved as made
$env:NEXA_LAYOUT_MODEL = 'off'         # the conversation that adds the rooms plans with no model; the model is asked below
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Nexa = Join-Path $N4 'builds\windows-x64\release\bin\nexa.exe'
$Fixture = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001\run1-20261001-0054.json'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
if (-not $Out) { $Out = Join-Path $N4 "docs\results\learning\l1-$stamp" }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
if (-not (Test-Path -LiteralPath $Nexa)) { "nexa.exe not found at $Nexa - build first"; exit 1 }
$summary = @("# L1 evidence through the CLI ($stamp)", '')
$verdicts = @{}

function RunNexa([string]$Label, [string[]]$Arguments) {
  $txt = Join-Path $Out "$Label.txt"
  $argLine = ($Arguments | ForEach-Object { '"' + ($_ -replace '"', '\"') + '"' }) -join ' '
  $p = Start-Process -FilePath $Nexa -ArgumentList $argLine -NoNewWindow -PassThru -RedirectStandardOutput $txt -RedirectStandardError "$txt.err"
  $null = $p.Handle
  if (-not $p.WaitForExit(900000)) { $p.Kill(); return @{ code = -1; text = 'timed out' } }
  return @{ code = $p.ExitCode; text = (Get-Content -LiteralPath $txt -Raw -Encoding UTF8) }
}

# 1. synthetic examples
$syn = Join-Path $Out 'synthetic.jsonl'
$r = RunNexa '1-synth' @('layout', 'synth', $syn, '600', '2026')
$summary += "## 1. Synthetic examples", '', '```', $r.text.Trim(), '```', ''

# 2. no person's examples, synthetic not asked for: refused
$emptyRecord = Join-Path $Out 'no-person-examples.jsonl'
New-Item -ItemType File -Force -Path $emptyRecord | Out-Null   # truly empty: no byte-order mark, no line
$r = RunNexa '2-learn-refused' @('learn', 'layout', '--record', $emptyRecord, '--synthetic', $syn, '--out', (Join-Path $Out 'refused'))
$verdicts['refused_without_evidence'] = ($r.code -eq 2) -and ($r.text -match 'Not trained: there is no labelled example')
$summary += "## 2. Training with no person's examples and synthetic not asked for (must be refused)", '', '```', $r.text.Trim(), '```', "exit $($r.code)", ''

# 3. synthetic asked for: a model, a manifest, a report; the verdict says evidence pending
$modelDir = Join-Path $Out 'model'
$r = RunNexa '3-learn-synthetic' @('learn', 'layout', '--record', $emptyRecord, '--synthetic', $syn, '--with-synthetic', '--out', $modelDir, '--members', '5', '--epochs', '300', '--seed', '17')
$verdicts['trained_on_synthetic'] = ($r.code -eq 0)
$verdicts['verdict_says_pending'] = ($r.text -match 'Verdict: mechanism implemented; independent learning evidence pending')
$summary += "## 3. Training with the synthetic examples (mechanism only)", '', '```', $r.text.Trim(), '```', "exit $($r.code)", ''

# 4. the person's own record on this machine, when there is one
$personRecord = Join-Path $N4 'builds\learning\layout-examples.jsonl'
if (Test-Path -LiteralPath $personRecord) {
  $r = RunNexa '4-learn-person' @('learn', 'layout', '--record', $personRecord, '--synthetic', $syn, '--out', (Join-Path $Out 'person'))
  $summary += "## 4. The person's record on this machine", '', '```', $r.text.Trim(), '```', "exit $($r.code)", ''
} else {
  $summary += "## 4. The person's record on this machine", '', "There is none at $personRecord - no person has reviewed a layout yet, and no measured plan has been entered. Independent evidence cannot exist until one is.", ''
}

# 5. a fresh home: the frozen answer with rooms added by talking (no model), then the model asked in shadow and in use
$homeDir = Join-Path $Out 'fresh-home'
$r = RunNexa '5a-rooms' @('converse', $Fixture, $homeDir, 'add a kitchen on the ground floor', 'add a living room on the ground floor', 'add a bathroom on the ground floor', 'make the kitchen 4 m long', 'make the kitchen 3 m wide', 'add 3 bedrooms on the first floor', 'add a bathroom on the first floor')
$homeFile = Join-Path $homeDir 'converse.understanding.json'
$summary += "## 5. A fresh home the model never saw", '', 'Rooms added by talking (no model):', '', '```', (($r.text -split "`n" | Where-Object { $_ -match '^TURN' }) -join "`n"), '```', ''
$model = Join-Path $modelDir 'layout-model.json'
foreach ($mode in @('shadow', 'use')) {
  $r = RunNexa "5-predict-$mode" @('layout', 'predict', $homeFile, '--model', $model, '--mode', $mode, '--out', (Join-Path $Out "predict-$mode"))
  $verdicts["predict_$mode"] = ($r.code -eq 0) -and ($r.text -match 'the same plan and the same proposals: yes') -and ($r.text -match 'is admitted')
  $verdicts["fresh_$mode"] = ($r.text -match '(\d+) of \1 band\(s\) are cases the model never saw')
  $summary += "Mode **$mode**:", '', '```', $r.text.Trim(), '```', "exit $($r.code)", ''
}

# 6. capture, on a scratch record that is deleted again
$scratchRecord = Join-Path $N4 "third_party\ai_agent_debugging\scratch\l1\capture-check-$stamp.jsonl"
$r = RunNexa '6-capture' @('layout', 'capture', $homeFile, 'accept', '--record', $scratchRecord, '--source', 'mechanism check by the agent - not a person review; deleted after the check')
$lines = if (Test-Path -LiteralPath $scratchRecord) { @(Get-Content -LiteralPath $scratchRecord) } else { @() }
$verdicts['capture_writes_one_line_per_band'] = ($r.code -eq 0) -and ($lines.Count -ge 2)
if (Test-Path -LiteralPath $scratchRecord) { Remove-Item -LiteralPath $scratchRecord -Force }
$summary += "## 6. Capture (scratch record, deleted after the check)", '', '```', $r.text.Trim(), '```', "lines written: $($lines.Count); deleted: $(-not (Test-Path -LiteralPath $scratchRecord))", ''

$summary += '## Checks', ''
foreach ($k in $verdicts.Keys | Sort-Object) { $summary += "- $k : $(if ($verdicts[$k]) { 'yes' } else { 'NO' })" }
$all = -not ($verdicts.Values -contains $false)
$summary += '', "All checks: $(if ($all) { 'yes' } else { 'NO' })."
$summary | Set-Content -LiteralPath (Join-Path $Out 'SUMMARY.md') -Encoding utf8
Get-ChildItem -LiteralPath $Out -Recurse -File | Where-Object { $_.Name -ne 'SHA256SUMS' } | ForEach-Object {
  "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.FullName.Substring($Out.Length + 1).Replace('\', '/'))"
} | Set-Content -LiteralPath (Join-Path $Out 'SHA256SUMS') -Encoding utf8
"learning-l1-evidence: $(if ($all) { 'all checks pass' } else { 'a check FAILED' }) -> $Out"
if ($all) { exit 0 } else { exit 1 }
