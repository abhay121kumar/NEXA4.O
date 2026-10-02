# Agent harness: the owner's 13:04 sentences said to the real Studio (no model) on the frozen run 1, at the owner's
# 1200x572 and at 1920x1080, one after the other in this window. The marker is written in finally. Pictures land in
# third_party/ai_agent_debugging/pictures/live-verify/owner1304-<size>-<stamp>/conversation-<k>.png.
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Harness = Join-Path $N4 'third_party\ai_agent_debugging\harness\verify-app-construction.ps1'
$Frozen = Join-Path $N4 'qa\tests\fixtures\baseline-v4-20261001\run1-20261001-0054.json'
$Mark = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness\owner1304-pictures.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA pictures of the owner''s 13:04 sentences (agent)'
$sentences = @('make the wall biger', 'make the walls bigger', 'add four windows in the walls', 'put a chimney on the roof',
               'add a kitchen on the ground floor', 'make the roop flat', 'make the Roof flat',
               'Increase the height of the ground floor by 0.5 m.', 'Make the ground-floor walls bigger.',
               'add 2 window in first floor in back side of home', 'there are six windows?', 'good nexa', 'chimney',
               'make the chimney bigger') -join '|'
# The first 1200x572 run after a 1920x1080 one comes out 1120x560 (three times on 2026-10-02), and the one after it at
# 1200x572 exactly (twice); writing the size into GameUserSettings.ini first did not help. So a short warm-up at the
# owner's size goes first, and its pictures are not used.
$taken = @()
try {
  foreach ($size in @(@(1200, 572, '-warmup'), @(1200, 572, ''), @(1920, 1080, ''))) {
    $label = 'owner1304-' + $size[0] + 'x' + $size[1] + $size[2]
    Write-Host "pictures at $($size[0]) x $($size[1]) $($size[2])"
    # the warm-up loads nothing (the file does not exist), so its pictures are the empty first screen a person sees
    if ($size[2]) { & $Harness -Understanding (Join-Path $N4 'third_party\ai_agent_debugging\scratch\n7\no-such-understanding.json') -Label $label -ResX $size[0] -ResY $size[1] -WatchdogSeconds 300 }
    else { & $Harness -Understanding $Frozen -Label $label -Conversation $sentences -ResX $size[0] -ResY $size[1] -WatchdogSeconds 900 }
    $taken += $label
  }
} finally {
  Set-Content -LiteralPath $Mark -Value ('taken=' + ($taken -join ',')) -Encoding utf8
}
