# Agent harness (2026-11-08, the owner: "give the comparison image so that I can compare"): three pictures side by side,
# each scaled to one height and labelled on top - the reference, NEXA before, NEXA now. A crop of each picture can be given
# as x,y,w,h (empty: the whole picture). D: only.
# Run: powershell -NoProfile -ExecutionPolicy Bypass -File compare-three.ps1 -Out <png> -A <png> -ALabel <text> [-ACrop x,y,w,h] -B ... -C ...
param([Parameter(Mandatory = $true)][string]$Out,
      [Parameter(Mandatory = $true)][string]$A, [string]$ALabel = '', [string]$ACrop = '',
      [Parameter(Mandatory = $true)][string]$B, [string]$BLabel = '', [string]$BCrop = '',
      [Parameter(Mandatory = $true)][string]$C, [string]$CLabel = '', [string]$CCrop = '',
      [int]$Height = 640)
Add-Type -AssemblyName System.Drawing
function Load([string]$path, [string]$crop) {
  $img = [System.Drawing.Image]::FromFile($path)
  if (-not $crop) { return $img }
  $v = $crop -split ',' | ForEach-Object { [int]$_ }
  $rect = New-Object System.Drawing.Rectangle($v[0], $v[1], $v[2], $v[3])
  $bmp = New-Object System.Drawing.Bitmap -ArgumentList $v[2], $v[3]
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.DrawImage($img, (New-Object System.Drawing.Rectangle(0, 0, $v[2], $v[3])), $rect, [System.Drawing.GraphicsUnit]::Pixel)
  $g.Dispose(); $img.Dispose()
  return $bmp
}
$imgs = @((Load $A $ACrop), (Load $B $BCrop), (Load $C $CCrop))
$labels = @($ALabel, $BLabel, $CLabel)
$labelH = 44; $gap = 16
$widths = $imgs | ForEach-Object { [int][math]::Round($_.Width * $Height / $_.Height) }
$total = ($widths | Measure-Object -Sum).Sum + $gap * 4
$canvasH = [int]($Height + $labelH + $gap)
$canvas = New-Object System.Drawing.Bitmap -ArgumentList ([int]$total), $canvasH
$g = [System.Drawing.Graphics]::FromImage($canvas)
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.Clear([System.Drawing.Color]::FromArgb(244, 243, 240))
$font = New-Object System.Drawing.Font('Segoe UI', 15, [System.Drawing.FontStyle]::Bold)
$brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(40, 40, 40))
$x = $gap
for ($i = 0; $i -lt 3; $i++) {
  $g.DrawString($labels[$i], $font, $brush, [single]$x, [single]10)
  $g.DrawImage($imgs[$i], $x, $labelH, $widths[$i], $Height)
  $x += $widths[$i] + $gap
}
$g.Dispose()
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Out) | Out-Null
$canvas.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$canvas.Dispose(); $imgs | ForEach-Object { $_.Dispose() }
if (Test-Path -LiteralPath $Out) { "written $Out ($total x $canvasH)" } else { "NOT written: $Out"; exit 1 }
