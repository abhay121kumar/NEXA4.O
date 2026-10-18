# Agent harness (N8 step 5, ML lane): the closed-form reading measured on the local 7B model, three runs. Each run is one
# `nexa converse` process on the frozen run 1 with three sentences the rules do not read; the model is started for the
# first of them and kept for the rest, so the first answer of a run includes loading the model. Seconds and tokens per
# answer come from converse.json. Nothing else may run on the machine meanwhile (a heavy run starves the model load).
# The marker is written in finally. Records go to docs/results/n8/ml-closed-reading-<stamp>/run-<k>/.
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Nexa = Join-Path $N4 'builds\windows-x64\release\bin\nexa.exe'
$Frozen = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001\run1-20261001-0054.json'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Out = Join-Path $N4 "docs\results\n8\ml-closed-reading-$stamp"
$Mark = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness\ml-closed.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA closed-form reading on the 7B, three runs (agent)'
$sentences = @("I'd like the upstairs to sit half a metre higher", 'can the ground level be a bit roomier', 'the top of the house should not be pointed')
$done = 0
try {
  New-Item -ItemType Directory -Force -Path $Out | Out-Null
  for ($k = 1; $k -le 3; $k++) {
    $dir = Join-Path $Out "run-$k"
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    Write-Host "run $k of 3"
    $all = @('converse', $Frozen, $dir) + $sentences
    $argLine = ($all | ForEach-Object { '"' + ($_ -replace '"', '\"') + '"' }) -join ' '
    $p = Start-Process -FilePath $Nexa -ArgumentList $argLine -NoNewWindow -PassThru -RedirectStandardOutput (Join-Path $dir 'converse.txt') -RedirectStandardError (Join-Path $dir 'converse.txt.err')
    $null = $p.Handle
    if (-not $p.WaitForExit(1200000)) { $p.Kill(); Write-Host "run $k timed out" } else { $done++ }
  }
} finally {
  Set-Content -LiteralPath $Mark -Value "runs=$done out=$Out" -Encoding utf8
}
