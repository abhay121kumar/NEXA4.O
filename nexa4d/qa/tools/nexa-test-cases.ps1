# NEXA's test cases, in one script (the owner, 2026-11-07, item 11 of the review: "create one test case script where you
# will run nexa live and all the test case need to pass ... when you make changes in the code for any new development or
# any bug"; and at 21:00: "list of test cases written in one script, after every change it will go through, like
# leetcode, codeforces").
#
# Every case is data, in one list: qa/tests/prompts/NEXA-TEST-CASES-v1.json - the owner's own briefs and the sentences of
# the owner's own runs, each with what NEXA must show and say at every step. This script runs the real NEXA application
# (the Studio built from this source) through every case at the owner's window size and at 1920x1080
# (qa/tools/acceptance-journeys.ps1), judges each step from its log and its picture (qa/tools/judge-acceptance.py), and
# prints one verdict per case: Accepted, Wrong answer on step N, Runtime error, Time limit exceeded
# (qa/tools/test-cases-verdict.py). A case marked live asks the local model with the answer cache off, at the first size;
# the second size takes the answer that run kept. Exit 0 only when every case is Accepted; nothing is reported done before.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File qa\tools\nexa-test-cases.ps1 [-Only id,id] [-Sizes 1200x572,1920x1080]
#
# Results: docs/results/acceptance/journeys-<stamp>/ (VERDICT.md, SUMMARY.md, one judge-<case>-<size>.txt per run).
param([string]$Only = '', [string]$Sizes = '1200x572,1920x1080', [string]$Spec = '')
$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Py = 'D:\personal project\NEXA-4\.tools\python-embed\python.exe'
if (-not $Spec) { $Spec = "$N4\qa\tests\prompts\NEXA-TEST-CASES-v1.json" }
$Results = "$N4\docs\results\acceptance"
$before = @(Get-ChildItem -LiteralPath $Results -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })
$argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "$N4\qa\tools\acceptance-journeys.ps1", '-Spec', $Spec, '-Sizes', $Sizes, '-LiveOnce')
if ($Only) { $argList += @('-Only', $Only) }
& powershell.exe @argList | Out-Null
$run = Get-ChildItem -LiteralPath $Results -Directory -ErrorAction SilentlyContinue | Where-Object { $before -notcontains $_.FullName } | Sort-Object LastWriteTime | Select-Object -Last 1
if (-not $run) { 'Runtime error: the cases did not run (no result folder)'; exit 2 }
& $Py -I "$N4\qa\tools\test-cases-verdict.py" $run.FullName $Spec
$code = $LASTEXITCODE
"Verdict: $($run.FullName)\VERDICT.md"
exit $code
