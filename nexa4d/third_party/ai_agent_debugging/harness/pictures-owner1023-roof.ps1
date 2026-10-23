# Agent harness (2026-10-23): the owner's run of 00:11 said again to the real Studio (no model) on its frozen answer:
# "make roof flat", then "make roof flat" again, then "take back"; at the owner's 1200x572 (after a warm-up at that size,
# whose pictures are not used) and at 1920x1080. Every step is photographed as conversation-<k>.png (k = 0 before the
# first sentence). The marker is written in finally. Pictures land in
# third_party/ai_agent_debugging/pictures/live-verify/owner1023-roof-<size>-<stamp>/.
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Harness = Join-Path $N4 'third_party\ai_agent_debugging\harness\verify-app-construction.ps1'
$Frozen = Join-Path $N4 'qa\tests\fixtures\owner-20261023-two-floor-house\understanding.json'
$Mark = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness\owner1023-roof-pictures.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA pictures of the owner''s 00:11 run (agent)'
$sentences = @('make roof flat', 'make roof flat', 'take back') -join '|'
$taken = @()
try {
  foreach ($size in @(@(1200, 572, '-warmup'), @(1200, 572, ''), @(1920, 1080, ''))) {
    $label = 'owner1023-roof-' + $size[0] + 'x' + $size[1] + $size[2]
    Write-Host "pictures at $($size[0]) x $($size[1]) $($size[2])"
    if ($size[2]) { & $Harness -Understanding (Join-Path $N4 'third_party\ai_agent_debugging\scratch\n7\no-such-understanding.json') -Label $label -ResX $size[0] -ResY $size[1] -WatchdogSeconds 300 }
    else { & $Harness -Understanding $Frozen -Label $label -Conversation $sentences -ResX $size[0] -ResY $size[1] -WatchdogSeconds 600 }
    $taken += $label
  }
} finally {
  Set-Content -LiteralPath $Mark -Value ('taken=' + ($taken -join ',') + ' | ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding utf8
}
