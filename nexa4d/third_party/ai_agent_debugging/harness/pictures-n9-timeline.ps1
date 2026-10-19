# Agent harness (N9, 2026-10-18): the home through time in the REAL Studio (no model) on the frozen run 1, at the owner's
# 1200x572 and at 1920x1080. The frozen N7 turns build the home; then the frozen N9 sentence plays its build; then
# "Make the first floor 50 cm taller." (the plan's checkpoint: the later stages change); then one picture at the start
# of every construction stage and at the end (-NexaStagePictures), each logged with the time, the stage and the pieces
# standing. The marker is written in finally.
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Harness = Join-Path $N4 'third_party\ai_agent_debugging\harness\verify-app-construction.ps1'
$Frozen = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001\run1-20261001-0054.json'
$Mark = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness\n9-pictures.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA pictures of the home through time (agent)'
$conv = Get-Content -LiteralPath (Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-CONVERSATION-HOME-v1.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$timeline = Get-Content -LiteralPath (Join-Path $N4 'qa\tests\prompts\ACCEPTANCE-TIMELINE-HOME-v1.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$sentences = (@($conv.turns | ForEach-Object { $_.say }) + @($timeline.instruction, 'Make the first floor 50 cm taller.')) -join '|'
$taken = @()
try {
  foreach ($size in @(@(1200, 572, '-warmup'), @(1200, 572, ''), @(1920, 1080, ''))) {
    $label = 'n9-timeline-' + $size[0] + 'x' + $size[1] + $size[2]
    Write-Host "pictures at $($size[0]) x $($size[1]) $($size[2])"
    if ($size[2]) { & $Harness -Understanding (Join-Path $N4 'third_party\ai_agent_debugging\scratch\n7\no-such-understanding.json') -Label $label -ResX $size[0] -ResY $size[1] -WatchdogSeconds 300 }
    else { & $Harness -Understanding $Frozen -Label $label -Conversation $sentences -ResX $size[0] -ResY $size[1] -WatchdogSeconds 900 -StagePictures }
    $taken += $label
  }
} finally {
  Set-Content -LiteralPath $Mark -Value ('taken=' + ($taken -join ',')) -Encoding utf8
}
