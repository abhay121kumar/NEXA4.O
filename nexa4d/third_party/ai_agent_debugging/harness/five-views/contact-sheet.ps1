# contact-sheet.ps1 - one picture of many small pictures with their names under them, so a choice between candidate
# materials can be made by looking once (E3). Windows PowerShell 5.1 with System.Drawing; nothing installed.
#   powershell -File contact-sheet.ps1 -Folder <folder of .jpg/.png> -Out <sheet.png> [-Cell 160] [-Columns 6]
param([Parameter(Mandatory = $true)][string]$Folder, [Parameter(Mandatory = $true)][string]$Out, [int]$Cell = 160, [int]$Columns = 6)
Add-Type -AssemblyName System.Drawing
$files = Get-ChildItem -LiteralPath $Folder -File | Where-Object { $_.Extension -match '\.(jpg|jpeg|png)$' } | Sort-Object Name
if ($files.Count -eq 0) { Write-Host 'no pictures'; exit 1 }
$rows = [math]::Ceiling($files.Count / $Columns)
$labelH = 22
$bmp = New-Object System.Drawing.Bitmap ($Columns * $Cell), ($rows * ($Cell + $labelH))
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.Clear([System.Drawing.Color]::White)
$font = New-Object System.Drawing.Font 'Arial', 9
$brush = [System.Drawing.Brushes]::Black
$i = 0
foreach ($f in $files) {
  $col = $i % $Columns; $row = [math]::Floor($i / $Columns)
  $x = $col * $Cell; $y = $row * ($Cell + $labelH)
  try {
    $img = [System.Drawing.Image]::FromFile($f.FullName)
    $g.DrawImage($img, $x + 2, $y + 2, $Cell - 4, $Cell - 4)
    $img.Dispose()
  } catch { $g.DrawString('unreadable', $font, $brush, $x + 4, $y + 40) }
  $g.DrawString($f.BaseName, $font, $brush, $x + 2, $y + $Cell)
  $i++
}
$g.Dispose()
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
Write-Host ("sheet: {0} pictures -> {1}" -f $files.Count, $Out)
