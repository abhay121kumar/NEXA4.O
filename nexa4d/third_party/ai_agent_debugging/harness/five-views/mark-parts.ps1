# Agent harness (2026-11-08, the owner: "first divide all the part of the house in one folder ... for each part highlight
# with red circle, one frame for each part", then: "you are not draw correctly what each part ... i did not means do circle
# only, you need to draw such that it cover properly"). One picture per part of a reference: the part's own area tinted red
# and a red line drawn just outside its edge, its number and name on a band above the picture (mistake 217).
#
# A part's area is built from the parts list (parts.json), in this order:
#   outline        polygons traced along the part's edges ([[x,y],...] in the reference's pixels), joined;
#   cut            polygons taken out (a window in a wall);
#   minus_regions  named polygons of the list's "regions" taken out (the house, in front of a tree);
#   minus_parts    other parts' finished areas taken out (the sofa standing on the deck);
#   pick           keep only the dark or the bright pixels of what is left (a tree against the sky), then
#   close / open   fill pin-holes / drop specks of that many pixels, never growing past what was left;
#   plus           polygons added last, whatever their light (the dark posts of a string of bright bulbs).
# D: only. Run: powershell -File mark-parts.ps1 -Reference <png> -Parts <parts.json> -OutDir <folder> [-Only 3,7]
param([Parameter(Mandatory = $true)][string]$Reference, [Parameter(Mandatory = $true)][string]$Parts,
      [Parameter(Mandatory = $true)][string]$OutDir, [int[]]$Only = @())
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
public static class PartMask {
  public static int[] Pixels(Bitmap b) {
    int w = b.Width, h = b.Height;
    BitmapData d = b.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
    int[] p = new int[w * h];
    for (int y = 0; y < h; y++) Marshal.Copy(new IntPtr(d.Scan0.ToInt64() + (long)y * d.Stride), p, y * w, w);
    b.UnlockBits(d);
    return p;
  }
  public static Bitmap FromPixels(int[] p, int w, int h) {
    Bitmap b = new Bitmap(w, h, PixelFormat.Format32bppArgb);
    BitmapData d = b.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
    for (int y = 0; y < h; y++) Marshal.Copy(p, y * w, new IntPtr(d.Scan0.ToInt64() + (long)y * d.Stride), w);
    b.UnlockBits(d);
    return b;
  }
  public static bool[] Stencil(Bitmap b) {
    int[] p = Pixels(b);
    bool[] m = new bool[p.Length];
    for (int i = 0; i < p.Length; i++) m[i] = ((p[i] >> 16) & 0xFF) > 127;
    return m;
  }
  public static int Luma(int c) {
    int r = (c >> 16) & 0xFF, g = (c >> 8) & 0xFF, bl = c & 0xFF;
    return (299 * r + 587 * g + 114 * bl) / 1000;
  }
  public static bool[] Pick(bool[] m, int[] p, bool dark, int t) {
    bool[] o = new bool[m.Length];
    for (int i = 0; i < m.Length; i++) if (m[i]) { int l = Luma(p[i]); o[i] = dark ? l < t : l >= t; }
    return o;
  }
  public static bool[] Or(bool[] a, bool[] b) { bool[] o = new bool[a.Length]; for (int i = 0; i < a.Length; i++) o[i] = a[i] || b[i]; return o; }
  public static bool[] And(bool[] a, bool[] b) { bool[] o = new bool[a.Length]; for (int i = 0; i < a.Length; i++) o[i] = a[i] && b[i]; return o; }
  public static bool[] AndNot(bool[] a, bool[] b) { bool[] o = new bool[a.Length]; for (int i = 0; i < a.Length; i++) o[i] = a[i] && !b[i]; return o; }
  public static bool[] Not(bool[] a) { bool[] o = new bool[a.Length]; for (int i = 0; i < a.Length; i++) o[i] = !a[i]; return o; }
  public static int Count(bool[] a) { int n = 0; for (int i = 0; i < a.Length; i++) if (a[i]) n++; return n; }
  public static bool[] Dilate(bool[] m, int w, int h, int r) {
    if (r <= 0) return (bool[])m.Clone();
    bool[] t = new bool[m.Length];
    for (int y = 0; y < h; y++) {
      int row = y * w, c = 0;
      for (int x = 0; x < Math.Min(r, w); x++) if (m[row + x]) c++;
      for (int x = 0; x < w; x++) {
        int add = x + r; if (add < w && m[row + add]) c++;
        t[row + x] = c > 0;
        int rem = x - r; if (rem >= 0 && m[row + rem]) c--;
      }
    }
    bool[] o = new bool[m.Length];
    for (int x = 0; x < w; x++) {
      int c = 0;
      for (int y = 0; y < Math.Min(r, h); y++) if (t[y * w + x]) c++;
      for (int y = 0; y < h; y++) {
        int add = y + r; if (add < h && t[add * w + x]) c++;
        o[y * w + x] = c > 0;
        int rem = y - r; if (rem >= 0 && t[rem * w + x]) c--;
      }
    }
    return o;
  }
  public static bool[] Erode(bool[] m, int w, int h, int r) { return Not(Dilate(Not(m), w, h, r)); }
  public static int[] Paint(int[] p, bool[] area, bool[] line) {
    int[] o = new int[p.Length];
    for (int i = 0; i < p.Length; i++) {
      if (line[i]) { o[i] = unchecked((int)0xFFE61414); continue; }
      if (area[i]) {
        int r = (p[i] >> 16) & 0xFF, g = (p[i] >> 8) & 0xFF, b = p[i] & 0xFF;
        r = (r * 60 + 255 * 40) / 100; g = (g * 60) / 100; b = (b * 60) / 100;
        o[i] = unchecked((int)0xFF000000) | (r << 16) | (g << 8) | b;
        continue;
      }
      o[i] = p[i];
    }
    return o;
  }
}
'@

$doc = Get-Content -Raw -LiteralPath $Parts -Encoding UTF8 | ConvertFrom-Json
$list = @($doc.parts)
$total = $list.Count
$src = New-Object System.Drawing.Bitmap -ArgumentList $Reference
$W = $src.Width; $H = $src.Height
$pixels = [PartMask]::Pixels($src)

function Get-PolygonArea($polys) {
  $bmp = New-Object System.Drawing.Bitmap -ArgumentList $W, $H
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.Clear([System.Drawing.Color]::Black)
  foreach ($poly in @($polys)) {
    $pts = [System.Drawing.PointF[]]@($poly | ForEach-Object { New-Object System.Drawing.PointF -ArgumentList ([single]$_[0]), ([single]$_[1]) })
    if ($pts.Count -ge 3) { $g.FillPolygon([System.Drawing.Brushes]::White, $pts) }
  }
  $g.Dispose()
  $m = [PartMask]::Stencil($bmp)
  $bmp.Dispose()
  return ,$m
}

$done = @{}
$visiting = @{}
function Get-Area([int]$n) {
  if ($done.ContainsKey($n)) { return ,$done[$n] }
  if ($visiting.ContainsKey($n)) { throw "part $n takes away a part that takes it away" }
  $visiting[$n] = $true
  $part = $list[$n - 1]
  $within = Get-PolygonArea $part.outline
  if ($part.cut) { $within = [PartMask]::AndNot($within, (Get-PolygonArea $part.cut)) }
  foreach ($r in @($part.minus_regions)) { if ($r) { $within = [PartMask]::AndNot($within, (Get-PolygonArea $doc.regions.$r)) } }
  foreach ($k in @($part.minus_parts)) { if ($k) { $within = [PartMask]::AndNot($within, (Get-Area ([int]$k))) } }
  $area = $within
  if ($part.pick) { $area = [PartMask]::Pick($area, $pixels, ($part.pick.light -eq 'dark'), [int]$part.pick.threshold) }
  if ($part.close) { $c = [int]$part.close; $area = [PartMask]::Erode(([PartMask]::Dilate($area, $W, $H, $c)), $W, $H, $c) }
  if ($part.open) { $o = [int]$part.open; $area = [PartMask]::Dilate(([PartMask]::Erode($area, $W, $H, $o)), $W, $H, $o) }
  $area = [PartMask]::And($area, $within)
  if ($part.plus) { $area = [PartMask]::Or($area, (Get-PolygonArea $part.plus)) }
  $visiting.Remove($n)
  $done[$n] = $area
  return ,$area
}

$band = 40
for ($n = 1; $n -le $total; $n++) {
  if ($Only.Count -gt 0 -and -not ($Only -contains $n)) { continue }
  $part = $list[$n - 1]
  $area = Get-Area $n
  $line = [PartMask]::AndNot(([PartMask]::Dilate($area, $W, $H, 3)), $area)
  $painted = [PartMask]::FromPixels(([PartMask]::Paint($pixels, $area, $line)), $W, $H)
  $frame = New-Object System.Drawing.Bitmap -ArgumentList $W, ([int]($H + $band))
  $g = [System.Drawing.Graphics]::FromImage($frame)
  $g.Clear([System.Drawing.Color]::White)
  $g.DrawImage($painted, 0, $band, $W, $H)
  $font = New-Object System.Drawing.Font('Segoe UI', 14, [System.Drawing.FontStyle]::Bold)
  $brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(200, 20, 20))
  $g.DrawString(('Part {0} of {1} ({2}): {3}' -f $n, $total, $part.group, $part.name), $font, $brush, [single]8, [single]8)
  $g.Dispose(); $painted.Dispose()
  $slug = ($part.name.ToLower() -replace '[^a-z0-9]+', '-').Trim('-')
  if ($slug.Length -gt 60) { $slug = $slug.Substring(0, 60).Trim('-') }
  $file = Join-Path $OutDir ('part-{0:D2}-{1}.png' -f $n, $slug)
  $frame.Save($file, [System.Drawing.Imaging.ImageFormat]::Png)
  $frame.Dispose()
  "{0}`t{1} px`t{2}" -f $n, ([PartMask]::Count($area)), $file
}
$src.Dispose()
