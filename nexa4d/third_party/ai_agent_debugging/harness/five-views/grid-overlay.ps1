# Agent harness (2026-11-08): a copy of a picture with a labelled grid every -Step pixels, to read where each part of it
# stands before marking it. D: only. Run: powershell -File grid-overlay.ps1 -In <png> -Out <png> [-Step 50]
param([Parameter(Mandatory = $true)][string]$In, [Parameter(Mandatory = $true)][string]$Out, [int]$Step = 50)
Add-Type -AssemblyName System.Drawing
$src = [System.Drawing.Image]::FromFile($In)
$bmp = New-Object System.Drawing.Bitmap -ArgumentList $src.Width, $src.Height
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.DrawImage($src, 0, 0, $src.Width, $src.Height)
$pen = New-Object System.Drawing.Pen -ArgumentList ([System.Drawing.Color]::FromArgb(150, 0, 255, 255)), 1
$font = New-Object System.Drawing.Font('Segoe UI', 9, [System.Drawing.FontStyle]::Bold)
$brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::Yellow)
for ($x = 0; $x -lt $src.Width; $x += $Step) { $g.DrawLine($pen, $x, 0, $x, $src.Height); $g.DrawString("$x", $font, $brush, [single]($x + 2), [single]2) }
for ($y = 0; $y -lt $src.Height; $y += $Step) { $g.DrawLine($pen, 0, $y, $src.Width, $y); $g.DrawString("$y", $font, $brush, [single]2, [single]($y + 2)) }
$g.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
"written $Out ($($src.Width) x $($src.Height))"
$bmp.Dispose(); $src.Dispose()
