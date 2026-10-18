# Agent harness: the frozen modification script said to the REAL Studio (no model) on the frozen run 1, at the owner's
# 1200x572 and at 1920x1080 - a picture of every step - and judged from the run's own log by
# qa/tools/judge-studio-modification.py. The order: "take that back" with nothing changed (control), the three N7 turns,
# "50 metres taller" (control), then the five modification turns. The marker is written in finally.
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Harness = Join-Path $N4 'third_party\ai_agent_debugging\harness\verify-app-construction.ps1'
$Frozen = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001\run1-20261001-0054.json'
$Mark = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness\n8-pictures.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA pictures of the frozen modification script (agent)'
$conv = Get-Content -LiteralPath (Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-CONVERSATION-HOME-v1.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$mod = Get-Content -LiteralPath (Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-MODIFICATION-HOME-v1.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$controlTooTall = @($mod.negative_controls | Where-Object { -not $_.when })[0].say
$sentences = (@('take that back') + @($conv.turns | ForEach-Object { $_.say }) + @($controlTooTall) + @($mod.turns | ForEach-Object { $_.say })) -join '|'
$taken = @()
try {
  foreach ($size in @(@(1200, 572, '-warmup'), @(1200, 572, ''), @(1920, 1080, ''))) {
    $label = 'n8-modification-' + $size[0] + 'x' + $size[1] + $size[2]
    Write-Host "pictures at $($size[0]) x $($size[1]) $($size[2])"
    if ($size[2]) { & $Harness -Understanding (Join-Path $N4 'third_party\ai_agent_debugging\scratch\n7\no-such-understanding.json') -Label $label -ResX $size[0] -ResY $size[1] -WatchdogSeconds 300 }
    else { & $Harness -Understanding $Frozen -Label $label -Conversation $sentences -ResX $size[0] -ResY $size[1] -WatchdogSeconds 900 }
    $taken += $label
  }
} finally {
  Set-Content -LiteralPath $Mark -Value ('taken=' + ($taken -join ',')) -Encoding utf8
}
