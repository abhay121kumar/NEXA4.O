# Keep logs/ readable without losing anything (board cell C1-W3-DO, 2026-10-01).
#
# Every log NEXA writes lives under <repo>/logs (owner rule 2026-09-27). This moves what is older than -Days into
# logs/archive/<yyyy-MM>/<subfolder>/..., keeping each file's relative path, so the current month stays short and every
# byte is still on disk. Nothing is ever deleted. A per-run folder under logs/runs moves as one folder.
#
#   powershell -File devops\tools\archive-old-logs.ps1              # list what would move (nothing is changed)
#   powershell -File devops\tools\archive-old-logs.ps1 -Apply       # move it
#   powershell -File devops\tools\archive-old-logs.ps1 -Days 60     # a different age
param([int]$Days = 30, [switch]$Apply, [string]$Logs = 'D:\personal project\NEXA-4\nexa4d\logs')
$ErrorActionPreference = 'Stop'
$Archive = Join-Path $Logs 'archive'
$cutoff = (Get-Date).AddDays(-$Days)
$moved = 0; $bytes = 0
"logs older than $Days days (before $($cutoff.ToString('yyyy-MM-dd'))) $(if ($Apply) { '-> moving to' } else { '-> would move to' }) $Archive"

function MoveOne([System.IO.FileSystemInfo]$Item, [string]$Relative) {
  $month = $Item.LastWriteTime.ToString('yyyy-MM')
  $dest = Join-Path (Join-Path $Archive $month) $Relative
  $size = if ($Item -is [System.IO.DirectoryInfo]) { (Get-ChildItem -LiteralPath $Item.FullName -Recurse -File | Measure-Object Length -Sum).Sum } else { $Item.Length }
  "  $Relative  ($([math]::Round($size / 1KB)) KB, $($Item.LastWriteTime.ToString('yyyy-MM-dd')))"
  if ($Apply) {
    New-Item -ItemType Directory -Force -Path (Split-Path $dest -Parent) | Out-Null
    if (Test-Path -LiteralPath $dest) { throw "refusing to overwrite $dest" }
    Move-Item -LiteralPath $Item.FullName -Destination $dest
  }
  $script:moved++; $script:bytes += $size
}

foreach ($sub in Get-ChildItem -LiteralPath $Logs -Directory | Where-Object { $_.Name -ne 'archive' }) {
  if ($sub.Name -eq 'runs') {
    # one folder per run: moved whole, judged by its newest file
    foreach ($run in Get-ChildItem -LiteralPath $sub.FullName -Directory) {
      $newest = Get-ChildItem -LiteralPath $run.FullName -Recurse -File | Sort-Object LastWriteTime -Descending | Select-Object -First 1
      if ($newest -and $newest.LastWriteTime -lt $cutoff) { MoveOne $run (Join-Path 'runs' $run.Name) }
    }
    continue
  }
  foreach ($f in Get-ChildItem -LiteralPath $sub.FullName -Recurse -File) {
    if ($f.LastWriteTime -lt $cutoff) { MoveOne $f ($f.FullName.Substring($Logs.Length + 1)) }
  }
}
"$moved item(s), $([math]::Round($bytes / 1MB, 2)) MB $(if ($Apply) { 'moved' } else { 'would move; nothing changed (add -Apply to move)' })"
