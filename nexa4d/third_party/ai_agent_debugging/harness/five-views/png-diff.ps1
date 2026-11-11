# png-diff.ps1 - how different two pictures are, in numbers: the mean absolute difference per channel (0 to 255), the
# share of pixels that differ by more than a threshold, and the mean brightness of each. Windows PowerShell 5.1 with
# System.Drawing; nothing installed. Used for "baked indirect on against off" (E1), "SSAO on against off" (E4) and
# "the jump at a scenario switch" (E7).
#   powershell -File png-diff.ps1 -A <a.png> -B <b.png> [-Threshold 8] [-Step 2]
param([Parameter(Mandatory = $true)][string]$A, [Parameter(Mandatory = $true)][string]$B, [int]$Threshold = 8, [int]$Step = 2)
Add-Type -AssemblyName System.Drawing
$ia = [System.Drawing.Bitmap]::FromFile($A)
$ib = [System.Drawing.Bitmap]::FromFile($B)
if ($ia.Width -ne $ib.Width -or $ia.Height -ne $ib.Height) { Write-Host ("sizes differ: {0}x{1} against {2}x{3}" -f $ia.Width, $ia.Height, $ib.Width, $ib.Height); exit 1 }
$sum = 0.0; $n = 0; $over = 0; $la = 0.0; $lb = 0.0
for ($y = 0; $y -lt $ia.Height; $y += $Step) {
  for ($x = 0; $x -lt $ia.Width; $x += $Step) {
    $pa = $ia.GetPixel($x, $y); $pb = $ib.GetPixel($x, $y)
    $d = ([math]::Abs($pa.R - $pb.R) + [math]::Abs($pa.G - $pb.G) + [math]::Abs($pa.B - $pb.B)) / 3.0
    $sum += $d; $n++
    if ($d -gt $Threshold) { $over++ }
    $la += (0.299 * $pa.R + 0.587 * $pa.G + 0.114 * $pa.B); $lb += (0.299 * $pb.R + 0.587 * $pb.G + 0.114 * $pb.B)
  }
}
$ia.Dispose(); $ib.Dispose()
Write-Host ("pixels sampled {0} (every {1}); mean abs difference {2:n2} of 255; {3:n1} % differ by more than {4}; mean brightness A {5:n1}, B {6:n1}" -f $n, $Step, ($sum / $n), (100.0 * $over / $n), $Threshold, ($la / $n), ($lb / $n))
