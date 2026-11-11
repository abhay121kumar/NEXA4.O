# Agent harness (2026-11-08): a crop of a picture, enlarged, to read where a part's edges stand before tracing them.
# With -Grid, faint lines every 10 source pixels and labelled lines every 50, labelled in the SOURCE picture's pixels,
# so a point read off the crop is a point of the whole picture. D: only.
# Run: powershell -File crop-zoom.ps1 -In <png> -Out <png> -Crop x,y,w,h [-Scale 3] [-Grid]
param([Parameter(Mandatory = $true)][string]$In, [Parameter(Mandatory = $true)][string]$Out,
      [Parameter(Mandatory = $true)][string]$Crop, [double]$Scale = 3, [switch]$Grid)
Add-Type -AssemblyName System.Drawing
$v = $Crop -split ',' | ForEach-Object { [int]$_ }
$src = [System.Drawing.Image]::FromFile($In)
$bmp = New-Object System.Drawing.Bitmap -ArgumentList ([int]($v[2] * $Scale)), ([int]($v[3] * $Scale))
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.DrawImage($src, (New-Object System.Drawing.Rectangle(0, 0, $bmp.Width, $bmp.Height)), (New-Object System.Drawing.Rectangle($v[0], $v[1], $v[2], $v[3])), [System.Drawing.GraphicsUnit]::Pixel)
if ($Grid) {
  $minor = New-Object System.Drawing.Pen -ArgumentList ([System.Drawing.Color]::FromArgb(70, 0, 255, 255)), 1
  $major = New-Object System.Drawing.Pen -ArgumentList ([System.Drawing.Color]::FromArgb(200, 0, 255, 255)), 1
  $font = New-Object System.Drawing.Font('Segoe UI', 10, [System.Drawing.FontStyle]::Bold)
  $brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::Yellow)
  $shade = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(160, 0, 0, 0))
  $x0 = [int]([math]::Ceiling($v[0] / 10.0) * 10)
  for ($x = $x0; $x -le $v[0] + $v[2]; $x += 10) {
    $px = [single](($x - $v[0]) * $Scale)
    if ($x % 50 -eq 0) { $g.DrawLine($major, $px, 0, $px, $bmp.Height); $g.FillRectangle($shade, $px + 1, 0, 34, 16); $g.DrawString("$x", $font, $brush, $px + 2, [single]0) }
    else { $g.DrawLine($minor, $px, 0, $px, $bmp.Height) }
  }
  $y0 = [int]([math]::Ceiling($v[1] / 10.0) * 10)
  for ($y = $y0; $y -le $v[1] + $v[3]; $y += 10) {
    $py = [single](($y - $v[1]) * $Scale)
    if ($y % 50 -eq 0) { $g.DrawLine($major, 0, $py, $bmp.Width, $py); $g.FillRectangle($shade, 0, $py + 1, 30, 16); $g.DrawString("$y", $font, $brush, [single]0, $py + 1) }
    else { $g.DrawLine($minor, 0, $py, $bmp.Width, $py) }
  }
}
$g.Dispose(); $src.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
"written $Out ($($bmp.Width) x $($bmp.Height))"
$bmp.Dispose()
