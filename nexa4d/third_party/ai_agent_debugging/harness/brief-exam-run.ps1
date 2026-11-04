# Agent harness (2026-10-29, checkpoint G1 of docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md): one split of
# the brief exam read by `nexa brief --file`, NEXA's model learning the words it does not know (through the answer
# cache), then scored by qa/tools/brief-exam.py. The held-out split is scored with --quiet: totals only, never its
# sentences. The learned words go to a scratch file, never the owner's. The marker is written in finally.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\brief-exam-run.ps1 -Split dev [-Python <python.exe>]
#
# The scorer needs only Python's own library: it runs with the Python inside the repository on D: unless -Python (or
# NEXA_PYTHON) names another, never whatever "python" the PATH finds first (2026-10-30, checkpoint 9 of the owner's review).
param([ValidateSet('dev', 'heldout')][string]$Split = 'dev', [string]$Words = '', [switch]$NoLearn, [string]$Python = '')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$Py = if ($Python) { $Python } elseif ($env:NEXA_PYTHON) { $env:NEXA_PYTHON } else { 'D:\personal project\NEXA-4\.tools\python-embed\python.exe' }
$Dir = "$Root\third_party\ai_agent_debugging\scratch\brief\exam"
New-Item -ItemType Directory -Force -Path $Dir | Out-Null
$Mark = "$Dir\$Split.done"
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$exam = "$Root\qa\tests\prompts\BRIEF-EXAM-$Split-v1.jsonl"
$out = "$Dir\$Split-readings-$stamp.jsonl"
$log = "$Dir\$Split-run-$stamp.log"
$score = "$Dir\$Split-score-$stamp.txt"
if (-not $Words) { $Words = "$Dir\brief-words-exam.json" }
$exitCode = -1
try {
  $argv = @('brief', '--file', "`"$exam`"", '--out', "`"$out`"", '--words', "`"$Words`"")
  if (-not $NoLearn) { $argv += '--learn' }
  $p = Start-Process -FilePath "$Root\builds\windows-x64\release\bin\nexa.exe" -ArgumentList $argv -WorkingDirectory $Root -NoNewWindow -PassThru -Wait -RedirectStandardOutput $log -RedirectStandardError "$log.err"
  $quiet = @(); if ($Split -eq 'heldout') { $quiet = @('--quiet') }
  # UTF-8 out (a PowerShell 5.1 redirect writes UTF-16; the sentences hold the rupee sign)
  $env:PYTHONIOENCODING = 'utf-8'
  $lines = & $Py -X utf8 "$Root\qa\tools\brief-exam.py" score --exam "$exam" --results "$out" --report "$Dir\$Split-score-$stamp.json" @quiet
  $exitCode = $LASTEXITCODE
  Set-Content -LiteralPath $score -Value $lines -Encoding utf8
} finally {
  Set-Content -LiteralPath $Mark -Value ("split=$Split exit=$exitCode readings=$out score=$score log=$log | " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
