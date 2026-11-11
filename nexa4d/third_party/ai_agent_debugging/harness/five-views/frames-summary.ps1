# frames-summary.ps1 - the steady-state frame time of a run from the engine's CSV profiler file (fv-game-run.ps1 keeps it
# as results/<tag>/frames.csv): only frames with a time count, and the statistics are over the last half of them, so the
# loading and shader stalls at the start are left out. Prints one line per file.
#   powershell -File frames-summary.ps1 -Files <frames.csv> [<frames.csv> ...]
param([Parameter(Mandatory = $true)][string[]]$Files)
foreach ($file in $Files) {
  if (-not (Test-Path -LiteralPath $file)) { Write-Host "$file : missing"; continue }
  $head = (Get-Content -LiteralPath $file -TotalCount 1) -split ','
  $idx = [array]::IndexOf($head, 'FrameTime')
  if ($idx -lt 0) { Write-Host "$file : no FrameTime column"; continue }
  $vals = @()
  foreach ($line in (Get-Content -LiteralPath $file | Select-Object -Skip 1)) { $f = $line -split ','; if ($f.Count -gt $idx -and $f[$idx] -match '^[0-9.]+$' -and [double]$f[$idx] -gt 0) { $vals += [double]$f[$idx] } }
  $all = $vals.Count
  if ($all -gt 20) { $vals = $vals[[int]($all / 2)..($all - 1)] }
  if ($vals.Count -eq 0) { Write-Host "$file : no frames"; continue }
  $sorted = $vals | Sort-Object
  $avg = ($vals | Measure-Object -Average).Average
  $med = $sorted[[int][math]::Floor(0.5 * ($sorted.Count - 1))]
  $p95 = $sorted[[int][math]::Floor(0.95 * ($sorted.Count - 1))]
  Write-Host ("{0}: {1} frames with a time, last {2}: average {3:n2} ms ({4:n1} fps), median {5:n2} ms, 95th percentile {6:n2} ms, worst {7:n2} ms" -f (Split-Path (Split-Path $file -Parent) -Leaf), $all, $vals.Count, $avg, (1000.0 / $avg), $med, $p95, $sorted[-1])
}
