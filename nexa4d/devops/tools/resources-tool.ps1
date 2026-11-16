# The resources tool: the only writer of resources\sources.json, the one central record of every file in resources\
# (docs/architecture/RESOURCES-FOLDER-RULES.md, rules 9 and 15; the owner, 2026-11-12: "this should never be a manual
# way, it should be automated by the small application script"; 2026-11-14: whenever anything is downloaded, its record
# must be there).
#
#   add       downloads each item of an items file into its place and writes its record at once: one file at a time,
#             under the site's speed limit, waiting as long as the site asks; a failed download leaves no file and no
#             empty folder, and nothing is ever overwritten
#   register  writes the record of each item of an items file whose file is already in its place (put there by another
#             tool, or before this tool existed)
#   check     every file has a record, every record has its file with the same checksum, no record lacks a field, every
#             folder follows the layout in resources\README.md; lists the angles each picture folder lacks (rule 11)
#             and the pictures that carry no camera record
#   list      writes the readable list of everything we have, made from the records
#   forget    takes away the record of each item of an items file whose file was removed on purpose; a record whose
#             file is still there is kept
#   describe  has NEXA's picture model (Qwen3-VL-8B-Instruct, on this machine) write what is inside the frame of every
#             picture whose record still says "not written yet" (rules 9 and 15): the summary, the main thing with its
#             box, every other thing, how they sit together, the light, the camera and what is hidden; marked as the
#             model's, with the date. The record is saved after every picture, so a stopped run carries on where it was.
#             With -Items, the pictures named there are described again (after a description was judged wrong by eye)
#   surfaces makes the surface pictures the Studio draws with, each from one real camera photo (the owner, 2026-11-15:
#             "nexa need to use for real photo frame generation and used in 4d"). For every style folder of the parts
#             the texture list names (-Catalogue, its "drawn_from"), the camera photos are tried, the nearest view
#             first: the most even squares of a photo are measured from its pixels, each cut square is shown to NEXA's
#             picture model, which says whether it shows only the material and estimates how wide it is in real life
#             (its estimate, said as its own); the first square it accepts is laid beside its mirror images, so it
#             repeats with no seam; its slow light-to-dark slope is taken out first (a slope repeats as bands), and
#             nothing else of the photo is changed. The pictures and their record go to
#             builds\resources\surfaces\ (made files live in builds, rule 3); the list's "sets" are written from the
#             record. resources\sources.json is not touched. A stopped run carries on where it was
#
# The picture model is loaded once in llama-server (127.0.0.1 only, below normal priority, its logs and temporary files
# in builds\resources\picture-model\). Each picture is sent turned as viewers show it (the model reads the stored pixels
# and would see a turned photo on its side) and no longer than 1200 px a side (the size that worked on 2026-11-12). It is
# asked in the way the owner accepted on 2026-11-12: the picture first, one description, then one question for the main
# thing's box (never every box in one answer). Where the model gives nothing for a part, the part says "not written yet".
#
# By itself it fills in what it can read or measure: what the folder says (the layout is read from resources\README.md,
# never written here, rule 8); the angle and light from the file name; the size and checksum; a picture's pixels, its
# turn, its camera and its measured colours; a saved page's title and address. What the source says (page, licence,
# author ...) comes in the items file. What is inside a picture's frame is written only by NEXA's picture model
# (rule 15); that step is not made yet, so every picture's record says so.
#
#   powershell -File devops\tools\resources-tool.ps1 check
#   powershell -File devops\tools\resources-tool.ps1 add -Items <items.json>
#   powershell -File devops\tools\resources-tool.ps1 register -Items <items.json>
#   powershell -File devops\tools\resources-tool.ps1 list
#   powershell -File devops\tools\resources-tool.ps1 forget -Items <items.json>
#   powershell -File devops\tools\resources-tool.ps1 describe [-Limit <how many pictures this run>]
#   powershell -File devops\tools\resources-tool.ps1 surfaces [-Limit <how many pictures this run>] [-Items <photos whose surfaces are made again>]
# An items file is a JSON list; each item: {"file": "<path under resources, with />", "url": "<address, add only>",
#   "bytes": <the size the source states, optional>, "source": {"page": ..., "title": ..., "licence": ..., ...}}.
# (PowerShell names ignore case: no two variables here differ only by case, and every loop variable is a word.)
param(
  [Parameter(Position = 0)][ValidateSet('add', 'register', 'check', 'list', 'forget', 'describe', 'surfaces')][string]$Action = 'check',
  [string]$Items,
  [string]$Resources = 'D:\personal project\NEXA-4\nexa4d\resources',
  [string]$ListOut = 'D:\personal project\NEXA-4\nexa4d\builds\resources\resources-list.md',
  # Wikimedia, the strictest site used so far: under 25 Mbps (2900K = 2,969,600 bytes a second = 23.8 Mbps; curl's K
  # counts 1024) and one file at a time.
  [string]$RateLimit = '2900K',
  [int]$GapSeconds = 30,
  [string]$UserAgent = 'resources-tool/1.0 (fetches free reference files one at a time)',
  # for "add", when this PC's own name service does not find a site (seen 2026-11-13 for github.com and 2026-11-16 for
  # bmtpc.org and others): the address of a resolver that answers over HTTPS, e.g. https://cloudflare-dns.com/dns-query;
  # the site's name is then looked up there. Empty: the PC's own name service, as before.
  [string]$NameLookup = '',
  [string]$Toolchain ='D:\personal project\NEXA-4\nexa4d\machine-learning\toolchain',
  [int]$Limit = 0,
  [int]$Port = 8099,
  # the texture list the Studio reads: its header says which picture folders are drawn as surfaces, its "sets" are written here
  [string]$Catalogue = 'D:\personal project\NEXA-4\nexa4d\backend\assets\knowledge\vocabulary\textures-v1.json'
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
Add-Type -AssemblyName System.Drawing
$RecordPath = Join-Path $Resources 'sources.json'
$NotKnown = 'not known'
$NoAngle = 'not in the name'
# Rule 11: the angles and lights a picture's name ends with (<what>-<angle>-<light>.<ext>; "edge" counts as "corner"),
# and top is wanted for floors and roofs only.
$Angles = @('front', 'left', 'right', 'close-up', 'corner', 'top')
$Lights = @('day', 'night')
$TopOnlyUnder = @('floors', 'roofs')
$PictureTypes = @('.jpg', '.jpeg', '.png')
$SourceFields = @('page', 'address', 'licence', 'author', 'obtained', 'how')
$CommonFields = @('file', 'kind', 'shows', 'bytes', 'sha256', 'recorded')
$PictureFields = @('angle', 'light', 'pixels', 'turn', 'camera', 'colours', 'real_size', 'photo_set', 'inside_the_frame')
$ModelName = "NEXA's picture model: Qwen3-VL-8B-Instruct (Q4_K_M), run on this machine by llama-server"
# The description asked of the picture model, in rule 9's parts; generic for any picture. {0} is what the picture is
# kept as (its own folders' words, Get-SubjectWords); {1} is $MarkedNote for a picture that carries a drawn marking, else
# empty. Since 2026-11-15, after all 161 descriptions were judged by eye (31 right, 113 with small faults, 17 wrong):
# with a red tint spoken of in every question the model wrote of one on ordinary photos; with no subject given it took a
# passing car, a lamp or the whole house as the main thing; and left free, it called corner views "straight on" and plain
# daylight "not sure" - so the camera's angle and distance and the time of day are now chosen from fixed words.
$DescribeQuestion = 'This picture is kept in an architect''s records as a picture of: {0}. {1}Describe it. Answer only with one JSON object with these keys: ' +
  '"summary": one sentence saying what the picture shows; ' +
  '"main_thing": {{"what": the thing the picture is kept for, as it appears here, "where": where it is in the picture (left, centre or right; top, middle or bottom), ' +
  '"looks": its colour, material, pattern, finish and details such as joints, edges and trims, "fixed_to": what it is fixed to or stands on}}; ' +
  '"other_things": a list of every other visible thing, each {{"what", "where", "looks"}} in a few words; ' +
  '"together": how the things sit together; ' +
  '"light": {{"time_of_day": one of these words: day / dusk or dawn / night, "direction": where the light comes from, "warm_or_cool": warm or cool, "lamps": on, off or none}}; ' +
  '"camera": {{"angle": one of these words: straight on / from a corner / from above / from below, "height": low, medium or high, "distance": one of these words: close / medium / far}} (exactly these three keys, each with one value); ' +
  '"hidden": what is hidden or cut off at the edges. ' +
  'Write only what you can see in the picture, and "not sure" only for what it truly does not show. Never give a size or a measurement.'
$MarkedNote = 'One part of it has been tinted red and outlined in red on purpose, to mark it: {0}. That marked part is the main thing: say in "summary" that it is marked, and describe what shows through the tint (the red is not its real colour). '
# Surfaces: the photos of these views (rule 11) can give a surface; a folder's photos are tried the most even first
# (Get-LargestSquareSpread), until one gives a surface. The square cut from a photo is written at $SurfaceTilePx a side (the picture
# is two of them each way), and a square smaller than $SurfaceLeastPx in the photo is not used (drawn at twice its size
# or more it would be a blur, not the material).
$SurfaceAngles = @('close-up', 'top', 'front', 'corner', 'edge', 'left', 'right')
$SurfaceTilePx = 1024
$SurfaceLeastPx = 512
# Which square of a photo is cut is MEASURED from its pixels, never left to the picture model (2026-11-15: asked for "the
# largest area of only the material" it gave the whole photo, wooden troughs, wall niches and a measuring tape included).
# Squares of these shares of the photo's shorter side are tried at every place, and for each share the most even place
# is kept; a square is "even" when, cut into 4 x 4 blocks, no block's average colour is further than $SurfaceEvenWithin
# levels (of 255, the three channels together) from the square's own. The largest square comes first, then the even
# squares, then the others (a brick or rubble wall is never even, block by block), each largest first. The number is this tool's and only orders the
# squares: the picture model is shown each cut square and says whether it shows only the material, and at most
# $SurfaceTries squares of a photo are shown to it.
$SurfaceShares = @(1.0, 0.85, 0.7, 0.6, 0.5, 0.4, 0.33)
$SurfaceEvenWithin = 20
$SurfaceTries = 4
# The least free memory with which the picture model is started (Start-PictureModel). The model's files are read from
# the disk as they are needed, so it runs with less free memory than their size, only slower (the owner, 2026-11-16: "i
# don't think we required 6GB space memory to run this script, i okay if it take long"; until then this tool asked for
# the files' size and 1000 MB on top, which the model had never had). The number is the lowest free memory on record at
# which a heavier load started and ran to its end on this PC: 4.1 GB, on 2026-11-15 at 17:45, when the app and the
# language model (7.7 GB together) ran for an hour and every check passed.
$ModelLeastFreeMb = 4000
# The two questions asked of the picture model about a cut square ({0} the material, {1} the part, from the photo's own
# folders): whether it shows only the material, then its real width. Generic for any material.
$OnlyQuestion = 'This picture should show only {0} ({1}), seen straight on and filling the whole picture. Is that so? ' +
  'Answer only with JSON: {{"only_the_material": true or false, "also_shows": anything else in it (an object, an opening, an edge, a shadow of something, another material), or "nothing"}}.'
$WidthQuestion = 'This picture shows {0} ({1}) filling the frame. Estimate how wide the real surface is, from the left edge of the picture to its right edge, in metres. ' +
  'Work it out from what the picture shows: the usual real size of one unit of the material and how many units lie across the picture, or the usual real size of a known thing in it. ' +
  'Do not take the size of the whole thing (a whole road, wall, roof, floor or lawn) as the width: the picture may show only a small part of it. ' +
  'When nothing in the picture gives the scale, give your best estimate from how such a surface usually looks at this closeness, and say so. ' +
  'Answer only with JSON: {{"width_m": a number, "sure": "high", "medium" or "low", "judged_by": the unit or thing you used, its usual size, and how many lie across the picture}}.'

function Read-Layout {
  # The layout of each top folder, from the "What goes where" table of resources\README.md: each back-quoted pattern,
  # e.g. `parts\<part>\<material>\<style>\`, is one layout, and <label> is a level named by its label.
  $byTop = @{}
  foreach ($line in Get-Content -LiteralPath (Join-Path $Resources 'README.md') -Encoding UTF8) {
    if ($line -notmatch '^\|\s*`([a-z-]+)\\`\s*\|') { continue }
    $top = $Matches[1]
    $patterns = New-Object System.Collections.Generic.List[object]
    foreach ($quoted in [regex]::Matches(($line -split '\|')[3], '`([^`]+)`')) {
      $patterns.Add([string[]]($quoted.Groups[1].Value.TrimEnd('\') -split '\\'))
    }
    $byTop[$top] = $patterns
  }
  $byTop
}

function Get-Shows([string[]]$FolderNames, $Layouts) {
  # Which layout the folders follow and what each level is: literal levels must match, a <label> level takes the
  # folder's name ("not given" when the folders end early), and folders past the layout are kept as "more".
  $best = $null; $bestScore = -1
  foreach ($layoutLevels in $Layouts) {
    $labels = [ordered]@{}; $literal = @(); $fits = $true; $score = 0
    for ($depth = 0; $depth -lt $layoutLevels.Count; $depth++) {
      $level = if ($depth -lt $FolderNames.Count) { $FolderNames[$depth] } else { $null }
      if ($layoutLevels[$depth] -match '^<(.+)>$') { $labels[$Matches[1]] = if ($level) { $level } else { 'not given' } }
      elseif ($level -eq $layoutLevels[$depth]) { $literal += $level; $score += 10 }
      else { $fits = $false; break }
    }
    if (-not $fits) { continue }
    $extra = @(if ($FolderNames.Count -gt $layoutLevels.Count) { $FolderNames[$layoutLevels.Count..($FolderNames.Count - 1)] })
    $score -= $extra.Count
    if ($score -gt $bestScore) {
      $shows = [ordered]@{ group = ($literal -join '/') }
      foreach ($label in $labels.Keys) { $shows[$label] = $labels[$label] }
      if ($extra.Count) { $shows['more'] = ($extra -join '/') }
      $best = $shows; $bestScore = $score
    }
  }
  $best
}

function Get-AngleAndLight([string]$FileName) {
  if ($FileName -match ('-(' + (($Angles + 'edge') -join '|') + ')-(' + ($Lights -join '|') + ')\.[a-z]+$')) { return @($Matches[1], $Matches[2]) }
  @($NoAngle, $NoAngle)
}

function Measure-Picture([string]$Path) {
  # pixels as shown (after the turn the camera wrote), the turn (EXIF orientation, 1 = stored upright), the camera
  # (EXIF make and model) and the colours: the average, and the three commonest at 8 levels a channel, on 64 x 64
  $img = [System.Drawing.Image]::FromFile($Path)
  try {
    $ids = $img.PropertyIdList
    $turn = 1
    if ($ids -contains 0x0112) { $turn = [int][BitConverter]::ToUInt16($img.GetPropertyItem(0x0112).Value, 0) }
    $camera = (@(foreach ($tagId in 0x010F, 0x0110) {
      if ($ids -contains $tagId) { [System.Text.Encoding]::ASCII.GetString($img.GetPropertyItem($tagId).Value).Trim([char]0, ' ') }
    }) -join ' ').Trim()
    $wide = $img.Width; $high = $img.Height
    if ($turn -ge 5 -and $turn -le 8) { $wide = $img.Height; $high = $img.Width }
    $small = New-Object System.Drawing.Bitmap 64, 64
    $pen = [System.Drawing.Graphics]::FromImage($small)
    $pen.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBilinear
    $pen.DrawImage($img, 0, 0, 64, 64)
    $pen.Dispose()
  } finally { $img.Dispose() }
  $sum = @(0, 0, 0); $bins = @{}
  for ($row = 0; $row -lt 64; $row++) {
    for ($column = 0; $column -lt 64; $column++) {
      $pixel = $small.GetPixel($column, $row)
      $sum[0] += $pixel.R; $sum[1] += $pixel.G; $sum[2] += $pixel.B
      $bin = '#{0:x2}{1:x2}{2:x2}' -f (($pixel.R -band 0xE0) + 16), (($pixel.G -band 0xE0) + 16), (($pixel.B -band 0xE0) + 16)
      $bins[$bin] = 1 + [int]$bins[$bin]
    }
  }
  $small.Dispose()
  $commonest = @($bins.GetEnumerator() | Sort-Object @{ e = 'Value'; Descending = $true }, @{ e = 'Key'; Descending = $false } |
    Select-Object -First 3 | ForEach-Object { '{0} {1}%' -f $_.Key, [math]::Round(100 * $_.Value / 4096) })
  [ordered]@{
    pixels = "$wide x $high"; turn = $turn; camera = $camera
    colours = [ordered]@{
      how = 'measured from the pixels, on the picture shrunk to 64 x 64; commonest at 8 levels a channel'
      average = '#{0:x2}{1:x2}{2:x2}' -f [int]($sum[0] / 4096), [int]($sum[1] / 4096), [int]($sum[2] / 4096)
      commonest = $commonest
    }
  }
}

function Read-Page([string]$Path) {
  # a saved web page's own title and the address it says it came from (its canonical link, or its og:url)
  $text = [System.IO.File]::ReadAllText($Path)
  $title = $NotKnown; $address = $NotKnown
  if ($text -match '(?is)<title[^>]*>(.*?)</title>') {
    $read = ([System.Net.WebUtility]::HtmlDecode($Matches[1]) -replace '\s+', ' ').Trim()
    if ($read) { $title = $read }
  }
  foreach ($tag in [regex]::Matches($text, '(?is)<(?:link|meta)\b[^>]*>')) {
    $tagText = $tag.Value
    if ($tagText -match '(?i)\brel\s*=\s*["'']canonical["'']' -and $tagText -match '(?i)\bhref\s*=\s*["'']([^"'']+)') { $address = $Matches[1]; break }
    if ($tagText -match '(?i)\bproperty\s*=\s*["'']og:url["'']' -and $tagText -match '(?i)\bcontent\s*=\s*["'']([^"'']+)') { $address = $Matches[1]; break }
  }
  [ordered]@{ title = $title; address = $address }
}

function Test-Type([string]$Path) {
  # the file is what its name says, by its first bytes: a JPEG, a PNG, a PDF or a web page; other kinds are taken as they are
  $head = New-Object byte[] 8
  $stream = [System.IO.File]::OpenRead($Path)
  try { [void]$stream.Read($head, 0, 8) } finally { $stream.Dispose() }
  switch ([System.IO.Path]::GetExtension($Path).ToLower()) {
    { $_ -in '.jpg', '.jpeg' } { return ($head[0] -eq 0xFF -and $head[1] -eq 0xD8 -and $head[2] -eq 0xFF) }
    '.png' { return ($head[0] -eq 0x89 -and $head[1] -eq 0x50 -and $head[2] -eq 0x4E -and $head[3] -eq 0x47) }
    '.pdf' { return ([System.Text.Encoding]::ASCII.GetString($head, 0, 4) -eq '%PDF') }
    { $_ -in '.html', '.htm' } { return ([System.IO.File]::ReadAllText($Path) -match '(?i)<html') }
    default { return $true }
  }
}

function Get-Sha([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLower() }

function Test-Empty($Candidate) {
  # nothing there: no value, a blank text or an empty list. An object, or a list of objects, is never empty (PowerShell
  # turns a list of objects into blank text, so a [string] test would call it empty: found on 2026-11-14's first test)
  if ($null -eq $Candidate) { return $true }
  if ($Candidate -is [string]) { return [string]::IsNullOrWhiteSpace($Candidate) }
  if ($Candidate -is [System.Collections.ICollection]) { return $Candidate.Count -eq 0 }
  $false
}

function Remove-EmptyFolders([string]$StartFolder) {
  # rule 7: a folder is there only while it holds a file
  while ($StartFolder.Length -gt $Resources.Length -and (Test-Path -LiteralPath $StartFolder) -and
         -not (Get-ChildItem -LiteralPath $StartFolder -Force | Select-Object -First 1)) {
    Remove-Item -LiteralPath $StartFolder
    $StartFolder = Split-Path $StartFolder -Parent
  }
}

function ConvertTo-Map($Facts) {
  # the source facts as an ordered map, whether they came from JSON or were made here
  $map = [ordered]@{}
  if ($Facts -is [System.Collections.IDictionary]) { foreach ($factName in $Facts.Keys) { $map[$factName] = $Facts[$factName] } }
  elseif ($Facts) { foreach ($property in $Facts.PSObject.Properties) { $map[$property.Name] = $property.Value } }
  $map
}

function New-Record([string]$File, $Facts, $Old) {
  $full = Join-Path $Resources ($File -replace '/', '\')
  $levels = $File -split '/'
  $top = $levels[0]
  $folders = @(if ($levels.Count -gt 2) { $levels[1..($levels.Count - 2)] })
  $shows = Get-Shows $folders $Layout[$top]
  $ext = [System.IO.Path]::GetExtension($File).ToLower()
  $isPicture = $top -eq 'pictures' -and $ext -in $PictureTypes
  $source = ConvertTo-Map $Facts
  foreach ($fieldName in $SourceFields) {
    if (-not $source.Contains($fieldName) -or [string]::IsNullOrWhiteSpace([string]$source[$fieldName])) { $source[$fieldName] = $NotKnown }
  }
  $record = [ordered]@{
    file = $File
    kind = $top
    shows = if ($shows) { $shows } else { 'its folder is not in the layout of resources\README.md' }
  }
  if (-not $isPicture) {
    $record.title = if ($source.Contains('title') -and $source['title']) { [string]$source['title'] } else { $NotKnown }
    if ($ext -in '.html', '.htm') {
      $page = Read-Page $full
      if ($record.title -eq $NotKnown) { $record.title = $page.title }
      if ($source['address'] -eq $NotKnown -and $page.address -ne $NotKnown) { $source['address'] = $page.address; $source['address_read_from'] = 'the saved page itself' }
    }
  }
  $record.bytes = (Get-Item -LiteralPath $full).Length
  $record.sha256 = Get-Sha $full
  $record.recorded = if ($Old -and $Old.recorded) { $Old.recorded } else { (Get-Date).ToString('yyyy-MM-dd') }
  if ($isPicture) {
    $angleAndLight = Get-AngleAndLight (Split-Path $full -Leaf)
    $record.angle = $angleAndLight[0]; $record.light = $angleAndLight[1]
    try { $measured = Measure-Picture $full }
    catch { $measured = [ordered]@{ pixels = "could not be read: $($_.Exception.Message)"; turn = $NotKnown; camera = ''; colours = $NotKnown } }
    $record.pixels = $measured.pixels
    $record.turn = $measured.turn
    $record.camera = if ($measured.camera) { "$($measured.camera) (in the file)" } elseif ($source.Contains('camera') -and $source['camera']) { "$($source['camera']) (in the source's record)" } else { $NotKnown }
    $record.colours = $measured.colours
    $record.real_size = if ($source.Contains('real_size') -and $source['real_size']) { $source['real_size'] } else { $NotKnown }
    $record.photo_set = if ($source.Contains('photo_set') -and $source['photo_set']) { $source['photo_set'] } else { $NotKnown }
    $record.inside_the_frame = if ($Old -and $Old.inside_the_frame -and $Old.inside_the_frame -notlike 'not written yet*') { $Old.inside_the_frame } else { "not written yet (only NEXA's picture model writes it, rule 15)" }
  }
  $record.source = $source
  $record
}

function Read-Records {
  $map = @{}
  if (Test-Path -LiteralPath $RecordPath) {
    foreach ($known in (Get-Content -LiteralPath $RecordPath -Raw -Encoding UTF8 | ConvertFrom-Json).files) { $map[$known.file] = $known }
  }
  $map
}

function Save-Records($RecordsByFile) {
  # sorted by file, one line per file, so a change to one file's record is one line in git (rule 15)
  [string[]]$keys = @($RecordsByFile.Keys)
  [Array]::Sort($keys, [System.StringComparer]::Ordinal)
  $lines = foreach ($key in $keys) { '  ' + (ConvertTo-Json -InputObject $RecordsByFile[$key] -Depth 12 -Compress) }
  $text = "{`n `"what`": `"The one central record of every file in nexa4d/resources (docs/architecture/RESOURCES-FOLDER-RULES.md, rules 9 and 15). Written only by devops/tools/resources-tool.ps1, never by hand.`",`n `"files`": [`n" +
          ($lines -join ",`n") + "`n ]`n}`n"
  [System.IO.File]::WriteAllText($RecordPath, $text, (New-Object System.Text.UTF8Encoding($false)))
}

function Read-Items {
  if (-not $Items) { throw "$Action needs -Items <items.json>" }
  Get-Content -LiteralPath $Items -Raw -Encoding UTF8 | ConvertFrom-Json
}

function Get-File([string]$Url, [string]$Dest) {
  # one download: under -RateLimit; on "too many requests" or "unavailable" it waits what the site asks (Retry-After,
  # at least 60 s and at most 900 s) and tries again, four tries in all
  $code = ''
  $lookupArgs = @(if ($NameLookup) { '--doh-url', $NameLookup })
  for ($try = 1; $try -le 4; $try++) {
    $out = @(& curl.exe @lookupArgs -s -L --max-time 300 --limit-rate $RateLimit -A $UserAgent -D - -o $Dest -w '\n%{http_code}' $Url)
    $code = [string]$out[-1]
    if ($code -notin '429', '503') { return $code }
    $wait = 60
    foreach ($line in $out) { if ($line -match '(?i)^retry-after:\s*(\d+)') { $wait = [int]$Matches[1] } }
    $wait = [math]::Min([math]::Max($wait, 60), 900)
    Remove-Item -LiteralPath $Dest -ErrorAction SilentlyContinue
    Write-Host "      $code for $(Split-Path $Dest -Leaf): waiting $wait s as the site asks (try $try)"
    Start-Sleep -Seconds $wait
  }
  $code
}

function Invoke-Add {
  $records = Read-Records
  $added = 0; $failed = New-Object System.Collections.Generic.List[string]
  foreach ($item in (Read-Items)) {
    $full = Join-Path $Resources ($item.file -replace '/', '\')
    if (Test-Path -LiteralPath $full) {
      if ($records.ContainsKey($item.file) -and $records[$item.file].sha256 -eq (Get-Sha $full)) { "kept  $($item.file)"; continue }
      throw "STOP: $($item.file) is there without a matching record; nothing is overwritten"
    }
    New-Item -ItemType Directory -Force -Path (Split-Path $full -Parent) | Out-Null
    $code = Get-File $item.url $full
    $size = if (Test-Path -LiteralPath $full) { (Get-Item -LiteralPath $full).Length } else { 0 }
    $ok = ($code -eq '200') -and ($size -gt 0) -and (Test-Type $full) -and ((-not $item.bytes) -or ([long]$item.bytes -eq $size))
    if ($ok) {
      $sourceFacts = ConvertTo-Map $item.source
      $sourceFacts['address'] = $item.url
      $sourceFacts['obtained'] = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
      $sourceFacts['how'] = 'downloaded by the resources tool'
      $records[$item.file] = New-Record $item.file $sourceFacts $null
      Save-Records $records   # after every file, so the record is true even if the run stops
      $added++
      'ok    {0,5:N1} MB  {1}' -f ($size / 1MB), $item.file
    } else {
      Remove-Item -LiteralPath $full -ErrorAction SilentlyContinue
      Remove-EmptyFolders (Split-Path $full -Parent)
      $failed.Add($item.file)
      "FAIL  http $code, $size bytes  $($item.file)"
    }
    Start-Sleep -Seconds $GapSeconds
  }
  "$added added and recorded, $($failed.Count) failed; records: $RecordPath"
  if ($failed.Count) { exit 3 }
}

function Invoke-Register {
  $records = Read-Records
  $count = 0; $missing = 0
  foreach ($item in (Read-Items)) {
    $full = Join-Path $Resources ($item.file -replace '/', '\')
    if (-not (Test-Path -LiteralPath $full)) { "MISSING  $($item.file): no file, so no record"; $missing++; continue }
    $records[$item.file] = New-Record $item.file $item.source $records[$item.file]
    $count++
  }
  Save-Records $records
  "$count recorded, $missing missing; records: $RecordPath"
  if ($missing) { exit 3 }
}

function Invoke-Forget {
  $records = Read-Records
  $forgotten = 0
  foreach ($item in (Read-Items)) {
    $full = Join-Path $Resources ($item.file -replace '/', '\')
    if (Test-Path -LiteralPath $full) { "KEPT  $($item.file): the file is still there, so its record stays"; continue }
    if ($records.ContainsKey($item.file)) { $records.Remove($item.file); $forgotten++; "forgot  $($item.file)" }
  }
  Save-Records $records
  "$forgotten record(s) taken away; records: $RecordPath"
}

function Start-PictureModel([string]$ServerLogs) {
  # llama-server with the picture model, on 127.0.0.1 only; -np 1 so one conversation has the whole context;
  # --image-min-tokens 1024 (Qwen-VL needs it for boxes); below normal priority so the PC stays usable
  $models = Join-Path $Toolchain 'models\qwen3-vl-8b-instruct'
  # Two checks before the model is started, after Windows crashed on 2026-11-15 at 18:37 while this model was being
  # read in (the disk stopped answering twice, System log stornvme 129, then bugcheck 0x1A: a page could not be read
  # back): no other model server or app of NEXA's is running (one heavy job at a time), and at least $ModelLeastFreeMb
  # of memory is free. Every start is written, with the memory free at that moment, to model-starts.log beside the
  # server's own logs, so the next change of that number is made from what was recorded.
  $modelFiles = @((Join-Path $models 'Qwen3VL-8B-Instruct-Q4_K_M.gguf'), (Join-Path $models 'mmproj-Qwen3VL-8B-Instruct-F16.gguf'))
  $filesMb = [int]((($modelFiles | ForEach-Object { (Get-Item -LiteralPath $_).Length }) | Measure-Object -Sum).Sum / 1MB)
  $freeMb = [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1KB)
  $alreadyRunning = @(Get-Process -Name 'llama-server', 'UnrealEditor*' -ErrorAction SilentlyContinue | ForEach-Object { "$($_.Name) ($($_.Id))" })
  if ($alreadyRunning.Count) {
    throw "the picture model was NOT started: another heavy job is running ($($alreadyRunning -join ', ')), and only one runs at a time. Nothing was changed; run this again when it has ended."
  }
  if ($freeMb -lt $ModelLeastFreeMb) {
    $largest = (Get-Process | Group-Object Name | ForEach-Object { [pscustomobject]@{ Program = $_.Name; Mb = [int](($_.Group | Measure-Object WorkingSet64 -Sum).Sum / 1MB) } } |
                Sort-Object Mb -Descending | Select-Object -First 5 | ForEach-Object { "$($_.Program) $($_.Mb) MB" }) -join ', '
    throw "the picture model was NOT started: $freeMb MB of memory is free and it is started with $ModelLeastFreeMb MB or more (its files are $filesMb MB and are read from the disk as needed). The largest programs now: $largest. Nothing was changed; run this again when that much memory is free."
  }
  [System.IO.File]::AppendAllText((Join-Path $ServerLogs 'model-starts.log'), "$((Get-Date).ToString('yyyy-MM-dd HH:mm:ss')) | started with $freeMb MB free; the model's files are $filesMb MB`r`n", (New-Object System.Text.UTF8Encoding($false)))
  $serverArgs = @('-m', "`"$($modelFiles[0])`"", '--mmproj', "`"$($modelFiles[1])`"",
    '--image-min-tokens', '1024', '-c', '8192', '-np', '1', '-t', '8', '--host', '127.0.0.1', '--port', "$Port", '--no-webui')
  $server = Start-Process -FilePath (Join-Path $Toolchain 'llama.cpp\llama-server.exe') -ArgumentList $serverArgs -PassThru -NoNewWindow `
    -RedirectStandardOutput (Join-Path $ServerLogs 'model-server.out') -RedirectStandardError (Join-Path $ServerLogs 'model-server.err')
  $null = $server.Handle
  try { $server.PriorityClass = 'BelowNormal' } catch {}
  for ($wait = 0; $wait -lt 120 -and -not $server.HasExited; $wait++) {
    Start-Sleep -Seconds 5
    try { if ((Invoke-WebRequest -Uri "http://127.0.0.1:$Port/health" -UseBasicParsing -TimeoutSec 5).StatusCode -eq 200) { return $server } } catch {}
  }
  if (-not $server.HasExited) { Stop-Process -Id $server.Id -Force }
  throw "the picture model's server did not start; its logs: $ServerLogs"
}

function Invoke-PictureModel($Content, [int]$MaxTokens) {
  # one question to the picture model; the settings of the test the owner accepted on 2026-11-12
  $body = @{ messages = @(@{ role = 'user'; content = $Content }); max_tokens = $MaxTokens; temperature = 0.7; top_k = 20; top_p = 0.8; cache_prompt = $true } |
    ConvertTo-Json -Depth 10 -Compress
  $reply = Invoke-WebRequest -Uri "http://127.0.0.1:$Port/v1/chat/completions" -Method Post -Body ([System.Text.Encoding]::UTF8.GetBytes($body)) `
    -ContentType 'application/json; charset=utf-8' -UseBasicParsing -TimeoutSec 3600
  $reader = New-Object System.IO.StreamReader($reply.RawContentStream, [System.Text.Encoding]::UTF8)
  [string](($reader.ReadToEnd() | ConvertFrom-Json).choices[0].message.content)
}

function Open-PictureTurned([string]$Path, $TurnValue) {
  # the picture at its full size, turned as viewers show it (EXIF orientation); the caller disposes it
  $turnNumber = 0; [void][int]::TryParse([string]$TurnValue, [ref]$turnNumber)
  $rotations = @{ 2 = 'RotateNoneFlipX'; 3 = 'Rotate180FlipNone'; 4 = 'Rotate180FlipX'; 5 = 'Rotate90FlipX'; 6 = 'Rotate90FlipNone'; 7 = 'Rotate270FlipX'; 8 = 'Rotate270FlipNone' }
  $turned = [System.Drawing.Image]::FromFile($Path)
  if ($rotations.ContainsKey($turnNumber)) { $turned.RotateFlip($rotations[$turnNumber]) }
  $turned
}

function Get-PictureAsShown([string]$Path, $TurnValue) {
  # the picture turned as viewers show it (EXIF orientation) and no longer than 1200 px a side, as a JPEG in memory
  $img = Open-PictureTurned $Path $TurnValue
  try {
    $scale = [math]::Min(1.0, 1200 / [math]::Max($img.Width, $img.Height))
    $shown = New-Object System.Drawing.Bitmap ([int]($img.Width * $scale)), ([int]($img.Height * $scale))
    $pen = [System.Drawing.Graphics]::FromImage($shown)
    $pen.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $pen.DrawImage($img, 0, 0, $shown.Width, $shown.Height)
    $pen.Dispose()
    $memory = New-Object System.IO.MemoryStream
    $shown.Save($memory, [System.Drawing.Imaging.ImageFormat]::Jpeg)
    $shownSize = "$($shown.Width) x $($shown.Height)"
    $shown.Dispose()
    [ordered]@{ base64 = [Convert]::ToBase64String($memory.ToArray()); size = $shownSize }
  } finally { $img.Dispose() }
}

function ConvertTo-Description([string]$ModelAnswer, [string]$SentSize) {
  # the model's answer as the record's "inside_the_frame"; a part the model left out says "not written yet"
  $notYet = 'not written yet (the model gave nothing for it)'
  $inside = [ordered]@{ written_by = $ModelName; written_on = (Get-Date).ToString('yyyy-MM-dd'); picture_sent = "turned as shown, $SentSize px" }
  $parsed = $null
  $open = $ModelAnswer.IndexOf('{'); $close = $ModelAnswer.LastIndexOf('}')
  if ($open -ge 0 -and $close -gt $open) { try { $parsed = $ModelAnswer.Substring($open, $close - $open + 1) | ConvertFrom-Json } catch { $parsed = $null } }
  if (-not $parsed) { $inside.summary = "not written yet (the model's answer could not be read as JSON; it is in the picture model's log)"; return $inside }
  foreach ($part in 'summary', 'main_thing', 'other_things', 'together', 'light', 'camera', 'hidden') {
    $value = $parsed.$part
    $inside[$part] = if (Test-Empty $value) { $notYet } else { $value }
  }
  if ($inside.main_thing -isnot [string]) { $inside.main_thing = ConvertTo-Map $inside.main_thing }
  $inside
}

function ConvertTo-BoxPercent([string]$ModelAnswer) {
  # Qwen-VL's boxes are on a 0..1000 scale of the picture's width and height
  if ($ModelAnswer -match '\[\s*(\d+(?:\.\d+)?)\s*,\s*(\d+(?:\.\d+)?)\s*,\s*(\d+(?:\.\d+)?)\s*,\s*(\d+(?:\.\d+)?)\s*\]') {
    return [ordered]@{ left = [math]::Round([double]$Matches[1] / 10, 1); top = [math]::Round([double]$Matches[2] / 10, 1)
                       right = [math]::Round([double]$Matches[3] / 10, 1); bottom = [math]::Round([double]$Matches[4] / 10, 1); by = 'the picture model' }
  }
  'not written yet (the model gave no box)'
}

function Get-SubjectWords($PictureRecord) {
  # what a picture is kept as: the words of its own folders (the levels of its layout, rule 5), without the top group
  $subject = foreach ($shown in $PictureRecord.shows.PSObject.Properties) {
    if ($shown.Name -ne 'group' -and $shown.Value -ne 'not given') { ([string]$shown.Value) -replace '[-/]', ' ' }
  }
  if ($subject) { $subject -join ', ' } else { [string]$PictureRecord.shows.group }
}

function Invoke-Describe {
  $records = Read-Records
  [string[]]$keys = @($records.Keys); [Array]::Sort($keys, [System.StringComparer]::Ordinal)
  # with -Items, the pictures named there are described again, whatever their record says now; else those not written yet
  [string[]]$again = @(if ($Items) { (Read-Items) | ForEach-Object { [string]$_.file } })
  $waiting = @($keys | Where-Object { $records[$_].kind -eq 'pictures' -and [System.IO.Path]::GetExtension($_).ToLower() -in $PictureTypes -and
                                      $(if ($again.Count) { $_ -in $again } else { ([string]$records[$_].inside_the_frame) -like 'not written yet*' }) })
  if ($Limit -gt 0) { $waiting = @($waiting | Select-Object -First $Limit) }
  "$($waiting.Count) picture(s) to describe"
  if (-not $waiting.Count) { return }
  $logFolder = Join-Path (Split-Path $ListOut -Parent) 'picture-model'
  New-Item -ItemType Directory -Force -Path $logFolder | Out-Null
  $env:TMP = $logFolder; $env:TEMP = $logFolder   # nothing of the server's on C:
  $answers = Join-Path $logFolder 'answers.jsonl'
  $utf8 = New-Object System.Text.UTF8Encoding($false)
  $server = Start-PictureModel $logFolder
  $described = 0
  try {
    foreach ($key in $waiting) {
      $started = Get-Date
      $known = $records[$key]
      $picture = Get-PictureAsShown (Join-Path $Resources ($key -replace '/', '\')) $known.turn
      $image = @{ type = 'image_url'; image_url = @{ url = "data:image/jpeg;base64,$($picture.base64)" } }
      # a picture whose own record holds the outline of a part drawn on it carries that marking (the frames cut from a house)
      $markedPart = if ($known.source -and $known.source.PSObject.Properties['outline_in_reference_pixels']) { [string]$known.source.part_name } else { '' }
      $question = $DescribeQuestion -f (Get-SubjectWords $known), $(if ($markedPart) { $MarkedNote -f $markedPart } else { '' })
      $answer = Invoke-PictureModel @($image, @{ type = 'text'; text = $question }) 2048
      [System.IO.File]::AppendAllText($answers, ((ConvertTo-Json -InputObject ([ordered]@{ file = $key; asked = 'description'; question = $question; answer = $answer }) -Compress) + "`n"), $utf8)
      $inside = ConvertTo-Description $answer $picture.size
      $mainThing = $inside.main_thing
      if ($mainThing -is [System.Collections.IDictionary] -and $mainThing.what -and ([string]$mainThing.what) -notlike 'not *') {
        $toFind = if ($markedPart) { "everything in the picture that is tinted red and outlined in red (the marked part: $markedPart), one box around all of it" } else { [string]$mainThing.what }
        $boxQuestion = "Find this in the picture: $toFind`nAnswer only with JSON: [{`"bbox_2d`": [x1, y1, x2, y2], `"label`": `"main thing`"}]. If it is not in the picture, answer []."
        $boxAnswer = Invoke-PictureModel @($image, @{ type = 'text'; text = $boxQuestion }) 200
        [System.IO.File]::AppendAllText($answers, ((ConvertTo-Json -InputObject ([ordered]@{ file = $key; asked = 'main thing box'; answer = $boxAnswer }) -Compress) + "`n"), $utf8)
        $mainThing.box_percent = ConvertTo-BoxPercent $boxAnswer
      }
      $known.inside_the_frame = $inside
      Save-Records $records   # after every picture, so a stopped run keeps what was written
      $described++
      "described  {0,4} s  {1}" -f [int]((Get-Date) - $started).TotalSeconds, $key
    }
  } finally {
    if ($server -and -not $server.HasExited) { Stop-Process -Id $server.Id -Force }
  }
  "$described picture(s) described; records: $RecordPath"
}

function Read-SurfaceRecord([string]$Path) {
  $map = @{}
  if (Test-Path -LiteralPath $Path) {
    foreach ($entry in (Get-Content -LiteralPath $Path -Raw -Encoding UTF8 | ConvertFrom-Json).surfaces) { $map[$entry.photo] = $entry }
  }
  $map
}

function Save-SurfaceRecord([string]$Path, $EntriesByPhoto) {
  # sorted by photo, one line per photo tried, like the central record
  [string[]]$photos = @($EntriesByPhoto.Keys)
  [Array]::Sort($photos, [System.StringComparer]::Ordinal)
  $lines = foreach ($photo in $photos) { '  ' + (ConvertTo-Json -InputObject $EntriesByPhoto[$photo] -Depth 8 -Compress) }
  $text = "{`n `"what`": `"Every photo of nexa4d/resources/pictures tried as a surface picture, and how each surface was made: the area of only the material and its real width are NEXA's picture model's (an estimate, not a measurement); the square, its size and its brightness are worked out from them and the pixels. Written only by devops/tools/resources-tool.ps1 (surfaces), never by hand.`",`n `"surfaces`": [`n" +
          ($lines -join ",`n") + "`n ]`n}`n"
  [System.IO.File]::WriteAllText($Path, $text, (New-Object System.Text.UTF8Encoding($false)))
}

function Measure-Surface($Bitmap) {
  # the picture's mean brightness as the engine's desaturation reads it (0.3 R + 0.59 G + 0.11 B, on linear values) and
  # its average colour, on the picture shrunk to 64 x 64
  $small = New-Object System.Drawing.Bitmap 64, 64
  $pen = [System.Drawing.Graphics]::FromImage($small)
  $pen.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $pen.DrawImage($Bitmap, 0, 0, 64, 64)
  $pen.Dispose()
  $grey = 0.0; $red = 0; $green = 0; $blue = 0
  for ($row = 0; $row -lt 64; $row++) {
    for ($column = 0; $column -lt 64; $column++) {
      $pixel = $small.GetPixel($column, $row)
      $linear = foreach ($channel in $pixel.R, $pixel.G, $pixel.B) { $share = $channel / 255.0; if ($share -le 0.04045) { $share / 12.92 } else { [math]::Pow(($share + 0.055) / 1.055, 2.4) } }
      $grey += 0.3 * $linear[0] + 0.59 * $linear[1] + 0.11 * $linear[2]
      $red += $pixel.R; $green += $pixel.G; $blue += $pixel.B
    }
  }
  $small.Dispose()
  [ordered]@{ mean_grey = [math]::Round($grey / 4096, 4); average = ('#{0:x2}{1:x2}{2:x2}' -f [int]($red / 4096), [int]($green / 4096), [int]($blue / 4096)) }
}

function Initialize-SurfaceLight {
  # The one pixel step that changes a photo's values (2026-11-15): a photo is hardly ever lit evenly, and a square
  # that is lighter towards one side, laid beside its mirror images, repeats as light and dark bands (seen in the
  # app: the lawn drew as stripes to the horizon). A plane is fitted to the square's brightness (least squares) and
  # every pixel is scaled by the square's mean brightness over the plane's there: the slow slope goes, the
  # material's own pattern stays. Compiled once a run, with the compiler's temporary files on D:.
  if ('NexaSurfaceLight' -as [type]) { return }
  $compileFolder = Join-Path (Split-Path $ListOut -Parent) 'picture-model'
  New-Item -ItemType Directory -Force -Path $compileFolder | Out-Null
  $env:TMP = $compileFolder; $env:TEMP = $compileFolder
  Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
public static class NexaSurfaceLight {
  // returns { mean brightness, the plane's rise from the left edge to the right, from the top edge to the bottom }, in levels of 255
  public static double[] Flatten(Bitmap picture) {
    int wide = picture.Width, high = picture.Height;
    BitmapData data = picture.LockBits(new Rectangle(0, 0, wide, high), ImageLockMode.ReadWrite, PixelFormat.Format24bppRgb);
    int stride = data.Stride;
    byte[] values = new byte[stride * high];
    Marshal.Copy(data.Scan0, values, 0, values.Length);
    double sum = 0, sumXX = 0, sumYY = 0, sumXL = 0, sumYL = 0;
    double midX = (wide - 1) / 2.0, midY = (high - 1) / 2.0;
    for (int y = 0; y < high; y++) {
      for (int x = 0; x < wide; x++) {
        int at = y * stride + x * 3;
        double light = 0.11 * values[at] + 0.59 * values[at + 1] + 0.3 * values[at + 2];
        double fromMidX = x - midX, fromMidY = y - midY;
        sum += light; sumXX += fromMidX * fromMidX; sumYY += fromMidY * fromMidY; sumXL += fromMidX * light; sumYL += fromMidY * light;
      }
    }
    double mean = sum / ((double)wide * high), riseX = sumXL / sumXX, riseY = sumYL / sumYY;
    for (int y = 0; y < high; y++) {
      for (int x = 0; x < wide; x++) {
        double plane = mean + riseX * (x - midX) + riseY * (y - midY);
        double gain = plane > 1.0 ? mean / plane : 1.0;
        if (gain < 0.5) gain = 0.5; else if (gain > 2.0) gain = 2.0;
        int at = y * stride + x * 3;
        for (int channel = 0; channel < 3; channel++) {
          double scaled = values[at + channel] * gain + 0.5;
          values[at + channel] = (byte)(scaled > 255.0 ? 255.0 : scaled);
        }
      }
    }
    Marshal.Copy(values, 0, data.Scan0, values.Length);
    picture.UnlockBits(data);
    return new double[] { mean, riseX * (wide - 1), riseY * (high - 1) };
  }
}
'@
}

function Save-SurfacePicture($TurnedPicture, [int]$FromLeft, [int]$FromTop, [int]$SquarePx, [string]$PicturePath) {
  # the square of the photo at $SurfaceTilePx a side, its slow light-to-dark slope taken out (Initialize-SurfaceLight),
  # laid beside its mirror images (as it is, mirrored left to right, mirrored top to bottom, and both), so the picture
  # repeats with no seam; returns the square's measured brightness and the slope that was taken out
  Initialize-SurfaceLight
  $tile = New-Object System.Drawing.Bitmap $SurfaceTilePx, $SurfaceTilePx
  $pen = [System.Drawing.Graphics]::FromImage($tile)
  $pen.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $pen.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
  $pen.DrawImage($TurnedPicture, (New-Object System.Drawing.Rectangle 0, 0, $SurfaceTilePx, $SurfaceTilePx), $FromLeft, $FromTop, $SquarePx, $SquarePx, [System.Drawing.GraphicsUnit]::Pixel)
  $pen.Dispose()
  $slope = [NexaSurfaceLight]::Flatten($tile)
  $whole = New-Object System.Drawing.Bitmap (2 * $SurfaceTilePx), (2 * $SurfaceTilePx)
  $pen = [System.Drawing.Graphics]::FromImage($whole)
  foreach ($quarter in @(@{ flip = 'RotateNoneFlipNone'; across = 0; down = 0 }, @{ flip = 'RotateNoneFlipX'; across = $SurfaceTilePx; down = 0 },
                         @{ flip = 'RotateNoneFlipY'; across = 0; down = $SurfaceTilePx }, @{ flip = 'RotateNoneFlipXY'; across = $SurfaceTilePx; down = $SurfaceTilePx })) {
    $copy = [System.Drawing.Bitmap]$tile.Clone()
    $copy.RotateFlip($quarter.flip)
    $pen.DrawImage($copy, $quarter.across, $quarter.down, $SurfaceTilePx, $SurfaceTilePx)
    $copy.Dispose()
  }
  $pen.Dispose()
  $codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
  $quality = New-Object System.Drawing.Imaging.EncoderParameters 1
  $quality.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), ([long]92)
  $whole.Save($PicturePath, $codec, $quality)
  $measured = Measure-Surface $tile
  $measured.light_slope = [ordered]@{ taken_out = 'a plane fitted to the square''s brightness; every pixel scaled by the mean over the plane there'
                                      left_to_right_levels = [math]::Round($slope[1], 1); top_to_bottom_levels = [math]::Round($slope[2], 1); of = 255; measured = 'from the pixels' }
  $tile.Dispose(); $whole.Dispose()
  $measured
}

function Find-EvenSquares($TurnedPicture) {
  # The squares of a photo worth showing to the picture model, largest first: for each share of the shorter side, the
  # place where the square is most even, kept when it is even enough ($SurfaceEvenWithin) and no smaller than
  # $SurfaceLeastPx in the photo. Measured on the photo shrunk to 96 px on its shorter side, with running sums of each
  # channel so a block's average colour is four look-ups.
  $shrink = 96.0 / [math]::Min($TurnedPicture.Width, $TurnedPicture.Height)
  $wide = [int][math]::Round($TurnedPicture.Width * $shrink); $high = [int][math]::Round($TurnedPicture.Height * $shrink)
  $small = New-Object System.Drawing.Bitmap $wide, $high
  $pen = [System.Drawing.Graphics]::FromImage($small)
  $pen.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $pen.DrawImage($TurnedPicture, 0, 0, $wide, $high)
  $pen.Dispose()
  $sums = New-Object 'double[,,]' ($high + 1), ($wide + 1), 3
  for ($row = 0; $row -lt $high; $row++) {
    for ($column = 0; $column -lt $wide; $column++) {
      $pixel = $small.GetPixel($column, $row)
      $levels = $pixel.R, $pixel.G, $pixel.B
      for ($channel = 0; $channel -lt 3; $channel++) {
        $sums[($row + 1), ($column + 1), $channel] = $levels[$channel] + $sums[$row, ($column + 1), $channel] + $sums[($row + 1), $column, $channel] - $sums[$row, $column, $channel]
      }
    }
  }
  $small.Dispose()
  $found = New-Object System.Collections.Generic.List[object]
  foreach ($portion in $SurfaceShares) {
    $sideSmall = [int][math]::Floor([math]::Min($wide, $high) * $portion)
    $sideFull = [int][math]::Floor($sideSmall / $shrink)
    if ($sideFull -lt $SurfaceLeastPx -or $sideSmall -lt 8) { continue }
    $step = [math]::Max(1, [int]($sideSmall / 8))
    $evenest = $null
    for ($rowStart = 0; $rowStart + $sideSmall -le $high; $rowStart += $step) {
      for ($columnStart = 0; $columnStart + $sideSmall -le $wide; $columnStart += $step) {
        # the square's own average colour, then the block furthest from it
        $own = 0.0, 0.0, 0.0
        for ($channel = 0; $channel -lt 3; $channel++) {
          $own[$channel] = ($sums[($rowStart + $sideSmall), ($columnStart + $sideSmall), $channel] - $sums[$rowStart, ($columnStart + $sideSmall), $channel] - $sums[($rowStart + $sideSmall), $columnStart, $channel] + $sums[$rowStart, $columnStart, $channel]) / ($sideSmall * $sideSmall)
        }
        $furthest = 0.0
        for ($blockRow = 0; $blockRow -lt 4; $blockRow++) {
          for ($blockColumn = 0; $blockColumn -lt 4; $blockColumn++) {
            $rowFrom = $rowStart + [int][math]::Floor($blockRow * $sideSmall / 4.0); $rowTo = $rowStart + [int][math]::Floor(($blockRow + 1) * $sideSmall / 4.0)
            $columnFrom = $columnStart + [int][math]::Floor($blockColumn * $sideSmall / 4.0); $columnTo = $columnStart + [int][math]::Floor(($blockColumn + 1) * $sideSmall / 4.0)
            $cells = ($rowTo - $rowFrom) * ($columnTo - $columnFrom)
            $apart = 0.0
            for ($channel = 0; $channel -lt 3; $channel++) {
              $blockMean = ($sums[$rowTo, $columnTo, $channel] - $sums[$rowFrom, $columnTo, $channel] - $sums[$rowTo, $columnFrom, $channel] + $sums[$rowFrom, $columnFrom, $channel]) / $cells
              $apart += ($blockMean - $own[$channel]) * ($blockMean - $own[$channel])
            }
            $apart = [math]::Sqrt($apart)
            if ($apart -gt $furthest) { $furthest = $apart }
          }
        }
        if (-not $evenest -or $furthest -lt $evenest.spread) { $evenest = @{ spread = $furthest; fromLeft = $columnStart; fromTop = $rowStart } }
      }
    }
    if ($evenest) {
      $found.Add([ordered]@{ left = [math]::Min([int]($evenest.fromLeft / $shrink), $TurnedPicture.Width - $sideFull); top = [math]::Min([int]($evenest.fromTop / $shrink), $TurnedPicture.Height - $sideFull)
                             side = $sideFull; spread = [math]::Round($evenest.spread, 1) })
    }
  }
  # the largest square first, whatever its evenness (when the photo shows only the material, more of it makes the better
  # surface: on 2026-11-15 the "most even" square of a wall of boards was two boards, and of an oak floor two planks);
  # then the even squares, then the rest (a brick or rubble wall is never "even", block by block), each largest first.
  # A square that mostly lies inside one already kept adds nothing and is left out - except inside the largest, which
  # every other lies in; at most $SurfaceTries are kept
  $largest = @($found | Select-Object -First 1)
  $smaller = @($found | Select-Object -Skip 1)
  $kept = New-Object System.Collections.Generic.List[object]
  foreach ($offered in ($largest + @($smaller | Where-Object { $_.spread -le $SurfaceEvenWithin }) + @($smaller | Where-Object { $_.spread -gt $SurfaceEvenWithin }))) {
    $inside = $false
    foreach ($earlier in $kept) {
      if ($largest.Count -and [object]::ReferenceEquals($earlier, $largest[0])) { continue }
      $sharedWide = [math]::Min($offered.left + $offered.side, $earlier.left + $earlier.side) - [math]::Max($offered.left, $earlier.left)
      $sharedHigh = [math]::Min($offered.top + $offered.side, $earlier.top + $earlier.side) - [math]::Max($offered.top, $earlier.top)
      if ($sharedWide -gt 0 -and $sharedHigh -gt 0 -and ($sharedWide * $sharedHigh) -gt 0.5 * [math]::Min($offered.side, $earlier.side) * [math]::Min($offered.side, $earlier.side)) { $inside = $true }
    }
    if (-not $inside) { $kept.Add($offered) }
    if ($kept.Count -ge $SurfaceTries) { break }
  }
  $kept
}

function Get-LargestSquareSpread([string]$PhotoKey, $PhotoRecord) {
  # how even a photo's largest square is (Find-EvenSquares' own measure; smaller is more even); a photo too small
  # for any square comes last
  $turned = Open-PictureTurned (Join-Path $Resources ($PhotoKey -replace '/', '\')) $PhotoRecord.turn
  try {
    $squares = @(Find-EvenSquares $turned)
    if ($squares.Count) { [double]$squares[0].spread } else { [double]::MaxValue }
  } finally { $turned.Dispose() }
}

function Get-SquareAsShown($TurnedPicture, [int]$FromLeft, [int]$FromTop, [int]$SquarePx) {
  # one square of the photo, no longer than 800 px a side, as a JPEG in memory (base64): what the picture model is shown
  $shownSide = [math]::Min($SquarePx, 800)
  $shown = New-Object System.Drawing.Bitmap $shownSide, $shownSide
  $pen = [System.Drawing.Graphics]::FromImage($shown)
  $pen.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $pen.DrawImage($TurnedPicture, (New-Object System.Drawing.Rectangle 0, 0, $shownSide, $shownSide), $FromLeft, $FromTop, $SquarePx, $SquarePx, [System.Drawing.GraphicsUnit]::Pixel)
  $pen.Dispose()
  $memory = New-Object System.IO.MemoryStream
  $shown.Save($memory, [System.Drawing.Imaging.ImageFormat]::Jpeg)
  $shown.Dispose()
  [Convert]::ToBase64String($memory.ToArray())
}

function New-Surface([string]$PhotoKey, $PhotoRecord, [string]$PartFolder, [string]$SurfaceFolder, [string]$AnswersLog) {
  # one photo: its most even squares, measured from the pixels and largest first, are shown to the picture model one at
  # a time until it says a square shows only the material; it then estimates that square's real width, and the square
  # is written. The material and the part are the photo's own folders (pictures/<part>/<material>/<style>/, or the part alone).
  $foldersAfterPart = @($PhotoKey.Substring("pictures/$PartFolder/".Length) -split '/')
  $material = if ($foldersAfterPart.Count -gt 1) { $foldersAfterPart[0] } else { ($PartFolder -split '/')[-1] }
  $style = if ($foldersAfterPart.Count -gt 2) { $foldersAfterPart[1] } else { '' }
  $materialWords = $material -replace '-', ' '
  $partWords = ($PartFolder -split '/')[-1] -replace '-', ' '
  $entry = [ordered]@{ photo = $PhotoKey; part = $PartFolder; material = $material; style = $style; asked_of = $ModelName; asked_on = (Get-Date).ToString('yyyy-MM-dd') }
  $full = Join-Path $Resources ($PhotoKey -replace '/', '\')
  $utf8 = New-Object System.Text.UTF8Encoding($false)
  $turned = Open-PictureTurned $full $PhotoRecord.turn
  try {
    $squares = @(Find-EvenSquares $turned)
    if (-not $squares.Count) { $entry.result = "no surface: the photo is too small for a square of $SurfaceLeastPx px"; return $entry }
    $entry.squares_shown = New-Object System.Collections.Generic.List[object]
    $chosen = $null; $image = $null
    foreach ($square in $squares) {
      $image = @{ type = 'image_url'; image_url = @{ url = "data:image/jpeg;base64,$(Get-SquareAsShown $turned $square.left $square.top $square.side)" } }
      $onlyAnswer = Invoke-PictureModel @($image, @{ type = 'text'; text = ($OnlyQuestion -f $materialWords, $partWords) }) 200
      [System.IO.File]::AppendAllText($AnswersLog, ((ConvertTo-Json -InputObject ([ordered]@{ file = $PhotoKey; asked = "does the square at $($square.left), $($square.top) of side $($square.side) px show only the material"; answer = $onlyAnswer }) -Compress) + "`n"), $utf8)
      $onlyIt = $false; $alsoShows = $NotKnown
      $open = $onlyAnswer.IndexOf('{'); $close = $onlyAnswer.LastIndexOf('}')
      if ($open -ge 0 -and $close -gt $open) {
        try {
          $parsed = $onlyAnswer.Substring($open, $close - $open + 1) | ConvertFrom-Json
          $onlyIt = [string]$parsed.only_the_material -eq 'True'
          if (-not (Test-Empty $parsed.also_shows)) { $alsoShows = [string]$parsed.also_shows }
        } catch { $onlyIt = $false }
      }
      $entry.squares_shown.Add([ordered]@{ left = $square.left; top = $square.top; side = $square.side; blocks_within = $square.spread; measured = 'from the pixels'
                                           only_the_material = $onlyIt; also_shows = $alsoShows; said_by = 'the picture model, shown the cut square' })
      if ($onlyIt) { $chosen = $square; break }
    }
    if (-not $chosen) { $entry.result = 'no surface: the picture model saw something else in every square shown to it'; return $entry }
    $side = $chosen.side
    $widthAnswer = Invoke-PictureModel @($image, @{ type = 'text'; text = ($WidthQuestion -f $materialWords, $partWords) }) 200
    [System.IO.File]::AppendAllText($AnswersLog, ((ConvertTo-Json -InputObject ([ordered]@{ file = $PhotoKey; asked = 'real width of the cut square'; answer = $widthAnswer }) -Compress) + "`n"), $utf8)
    $widthM = 0.0; $judgedBy = $NotKnown; $howSure = $NotKnown
    $open = $widthAnswer.IndexOf('{'); $close = $widthAnswer.LastIndexOf('}')
    if ($open -ge 0 -and $close -gt $open) {
      try {
        $parsed = $widthAnswer.Substring($open, $close - $open + 1) | ConvertFrom-Json
        [void][double]::TryParse([string]$parsed.width_m, [System.Globalization.NumberStyles]::Float, [System.Globalization.CultureInfo]::InvariantCulture, [ref]$widthM)
        if (-not (Test-Empty $parsed.judged_by)) { $judgedBy = [string]$parsed.judged_by }
        if (-not (Test-Empty $parsed.sure)) { $howSure = [string]$parsed.sure }
      } catch { $widthM = 0.0 }
    }
    if ($widthM -le 0) { $entry.result = 'no surface: the picture model could not judge how wide the square is, so its real size is not known'; return $entry }
    $squareLeft = $chosen.left
    $squareTop = $chosen.top
    $relative = $PhotoKey.Substring('pictures/'.Length)
    $surface = $relative.Substring(0, $relative.LastIndexOf('.')) + '-surface.jpg'
    $outPath = Join-Path $SurfaceFolder ($surface -replace '/', '\')
    New-Item -ItemType Directory -Force -Path (Split-Path $outPath -Parent) | Out-Null
    $measured = Save-SurfacePicture $turned $squareLeft $squareTop $side $outPath
    $tileWidthM = $widthM
    $entry.square_width_m = [ordered]@{ value = $widthM; by = "the picture model's estimate, not a measurement"; sure = $howSure; judged_by = $judgedBy }
    $entry.square_in_photo_px = [ordered]@{ left = $squareLeft; top = $squareTop; side = $side; photo = "$($turned.Width) x $($turned.Height), turned as shown" }
    $entry.surface = $surface
    $entry.tile_width_m = [math]::Round($tileWidthM, 3)
    $entry.repeat_width_m = [math]::Round(2 * $tileWidthM, 3)
    $entry.mean_grey = $measured.mean_grey
    $entry.average = $measured.average
    $entry.light_slope = $measured.light_slope
    $entry.result = 'made'
  } finally { $turned.Dispose() }
  $entry
}

function Save-Catalogue($EntriesByPhoto, [string]$SurfaceFolder) {
  # the texture list's header is kept as it is; only its "sets" are written, one line each, from the surfaces made
  $doc = Get-Content -LiteralPath $Catalogue -Raw -Encoding UTF8 | ConvertFrom-Json
  [string[]]$photos = @($EntriesByPhoto.Keys)
  [Array]::Sort($photos, [System.StringComparer]::Ordinal)
  $setLines = New-Object System.Collections.Generic.List[string]
  foreach ($photo in $photos) {
    $entry = $EntriesByPhoto[$photo]
    if ($entry.result -ne 'made' -or -not (Test-Path -LiteralPath (Join-Path $SurfaceFolder ($entry.surface -replace '/', '\')))) { continue }
    $slash = $entry.surface.LastIndexOf('/')
    # what the photo's own name says it shows: the name without its view and its light (rule 10: the name says what it is)
    $photoName = [System.IO.Path]::GetFileNameWithoutExtension($photo)
    $viewAndLight = Get-AngleAndLight ([System.IO.Path]::GetFileName($photo))
    $namedAs = if ($viewAndLight[0] -ne $NoAngle) { $photoName.Substring(0, $photoName.Length - "-$($viewAndLight[0])-$($viewAndLight[1])".Length) } else { $photoName }
    $set = [ordered]@{
      material = ($entry.material -replace '-', ' '); part = $entry.part; style = $entry.style; named = ($namedAs -replace '-', ' '); set = $photoName
      folder = $entry.surface.Substring(0, $slash); color = $entry.surface.Substring($slash + 1)
      size_cm = [math]::Round(100 * $entry.repeat_width_m, 1); mean_grey = $entry.mean_grey; tint = @(1, 1, 1); turn_quarter = $false; continuous = $true
      source = "resources/$photo"
      basis = "cut from this camera photo by the resources tool ($($entry.asked_on)): its most even square, measured from the pixels; NEXA's picture model was shown the square and said it shows only the material, and estimated its real width ($($entry.square_width_m.value) m, how sure: $($entry.square_width_m.sure), judged by: $($entry.square_width_m.judged_by)) - an estimate, not a measurement; one repeat is the square beside its mirror image"
    }
    $setLines.Add('    ' + (ConvertTo-Json -InputObject $set -Depth 6 -Compress))
  }
  $headLines = foreach ($property in $doc.PSObject.Properties) {
    if ($property.Name -ne 'sets') { '  ' + (ConvertTo-Json -InputObject $property.Name) + ': ' + (ConvertTo-Json -InputObject $property.Value -Depth 8 -Compress) }
  }
  $text = "{`n" + ($headLines -join ",`n") + ",`n  `"sets`": [`n" + ($setLines -join ",`n") + "`n  ]`n}`n"
  [System.IO.File]::WriteAllText($Catalogue, $text, (New-Object System.Text.UTF8Encoding($false)))
  $setLines.Count
}

function Invoke-Surfaces {
  $records = Read-Records
  $drawnFrom = (Get-Content -LiteralPath $Catalogue -Raw -Encoding UTF8 | ConvertFrom-Json).drawn_from
  [string[]]$partFolders = @($drawnFrom.PSObject.Properties | ForEach-Object { [string]$_.Value } | Sort-Object -Unique)
  $surfaceRoot = Join-Path (Split-Path $ListOut -Parent) 'surfaces'
  $surfaceRecord = Join-Path $surfaceRoot 'surfaces.json'
  New-Item -ItemType Directory -Force -Path $surfaceRoot | Out-Null
  $entries = Read-SurfaceRecord $surfaceRecord
  # with -Items: the photos named there are forgotten here (their entry, and the surface picture made from them), so
  # their folders are made again below - after a surface was judged poor by eye, or the way of making changed
  if ($Items) {
    foreach ($item in (Read-Items)) {
      $again = [string]$item.file
      if (-not $entries.ContainsKey($again)) { "not in the surface record, nothing to make again: $again"; continue }
      if ($entries[$again].surface) {
        $olderPicture = Join-Path $surfaceRoot ($entries[$again].surface -replace '/', '\')
        if (Test-Path -LiteralPath $olderPicture) { Remove-Item -LiteralPath $olderPicture -Force }
      }
      $entries.Remove($again)
      "to be made again: $again"
    }
    Save-SurfaceRecord $surfaceRecord $entries
  }
  # the photos that can be a surface, by their folder: a camera photo (its record names the camera) of a part the list
  # draws, taken straight on
  $byFolder = @{}; $partOf = @{}
  [string[]]$keys = @($records.Keys); [Array]::Sort($keys, [System.StringComparer]::Ordinal)
  foreach ($key in $keys) {
    $known = $records[$key]
    $part = $partFolders | Where-Object { $key.StartsWith("pictures/$_/") } | Select-Object -First 1
    if (-not $part -or $known.kind -ne 'pictures' -or $known.camera -eq $NotKnown -or $known.angle -notin $SurfaceAngles) { continue }
    $folder = $key.Substring(0, $key.LastIndexOf('/'))
    if (-not $byFolder.ContainsKey($folder)) { $byFolder[$folder] = New-Object System.Collections.Generic.List[string] }
    $byFolder[$folder].Add($key); $partOf[$key] = $part
  }
  # per folder with no surface yet: its photos not tried yet, the one whose largest square is the most even first
  # (measured from its pixels: a photo of only the material, evenly lit, comes before a street or a room; until
  # 2026-11-15 the view in the photo's name decided, and a lawn photographed at a slant, lighter towards the far
  # end, came before one photographed from above and drew as stripes to the horizon)
  [string[]]$folders = @($byFolder.Keys); [Array]::Sort($folders, [System.StringComparer]::Ordinal)
  $waiting = New-Object System.Collections.Generic.List[object]; $photoCount = 0
  foreach ($folder in $folders) {
    if (@($entries.Values | Where-Object { $_.result -eq 'made' -and $_.photo.StartsWith("$folder/") }).Count) { continue }
    $toTry = @($byFolder[$folder] | Where-Object { -not $entries.ContainsKey($_) } | Sort-Object { Get-LargestSquareSpread $_ $records[$_] }, { $_ })
    if ($toTry.Count) { $waiting.Add([ordered]@{ folder = $folder; photos = $toTry }); $photoCount += $toTry.Count }
  }
  "$($folders.Count) folder(s) of straight-on camera photos under: $($partFolders -join ', '); $($waiting.Count) with no surface yet, $photoCount photo(s) to try at most"
  if ($waiting.Count) {
    $logFolder = Join-Path (Split-Path $ListOut -Parent) 'picture-model'
    New-Item -ItemType Directory -Force -Path $logFolder | Out-Null
    $env:TMP = $logFolder; $env:TEMP = $logFolder   # nothing of the server's on C:
    $server = Start-PictureModel $logFolder
    $asked = 0; $madeNow = 0
    try {
      foreach ($group in $waiting) {
        foreach ($key in $group.photos) {
          if ($Limit -gt 0 -and $asked -ge $Limit) { break }
          $started = Get-Date; $asked++
          $entry = New-Surface $key $records[$key] $partOf[$key] $surfaceRoot (Join-Path $logFolder 'answers.jsonl')
          $entries[$key] = $entry
          Save-SurfaceRecord $surfaceRecord $entries   # after every photo, so a stopped run keeps what was made
          "{0,4} s  {1}  {2}" -f [int]((Get-Date) - $started).TotalSeconds, $key, $(if ($entry.result -eq 'made') { "-> surface, one repeat $($entry.repeat_width_m) m" } else { "-> $($entry.result)" })
          if ($entry.result -eq 'made') { $madeNow++; break }
        }
        if ($Limit -gt 0 -and $asked -ge $Limit) { break }
      }
    } finally {
      if ($server -and -not $server.HasExited) { Stop-Process -Id $server.Id -Force }
    }
    "$asked photo(s) tried, $madeNow surface(s) made"
  }
  # a surface written before a step of the writing existed (it has no light_slope) is written again from its own
  # recorded square: the same cut, the same width, no question asked of the picture model again
  [string[]]$madePhotos = @($entries.Keys); [Array]::Sort($madePhotos, [System.StringComparer]::Ordinal)
  foreach ($madePhoto in $madePhotos) {
    $older = $entries[$madePhoto]
    if ($older.result -ne 'made' -or $older.light_slope -or -not $records.ContainsKey($madePhoto)) { continue }
    $olderTurned = Open-PictureTurned (Join-Path $Resources ($madePhoto -replace '/', '\')) $records[$madePhoto].turn
    try {
      $again = Save-SurfacePicture $olderTurned ([int]$older.square_in_photo_px.left) ([int]$older.square_in_photo_px.top) ([int]$older.square_in_photo_px.side) (Join-Path $surfaceRoot ($older.surface -replace '/', '\'))
    } finally { $olderTurned.Dispose() }
    $older.mean_grey = $again.mean_grey; $older.average = $again.average
    $older | Add-Member -NotePropertyName light_slope -NotePropertyValue $again.light_slope -Force
    "written again from its recorded square: $($older.surface) (slope taken out: $($again.light_slope.left_to_right_levels) across, $($again.light_slope.top_to_bottom_levels) down)"
  }
  Save-SurfaceRecord $surfaceRecord $entries
  $setCount = Save-Catalogue $entries $surfaceRoot
  "$setCount surface set(s) written to $Catalogue; how each was made: $surfaceRecord"
}

function Get-ResourceFiles {
  # every file inside a top folder of resources\ (the files at the top, README.md and sources.json, are the folder's own)
  foreach ($top in Get-ChildItem -LiteralPath $Resources -Directory) {
    foreach ($found in Get-ChildItem -LiteralPath $top.FullName -Recurse -File) { $found.FullName.Substring($Resources.Length + 1) -replace '\\', '/' }
  }
}

function Invoke-Check {
  $records = Read-Records
  $problems = New-Object System.Collections.Generic.List[string]
  $files = @(Get-ResourceFiles)
  foreach ($relative in $files) { if (-not $records.ContainsKey($relative)) { $problems.Add("no record: $relative") } }
  [string[]]$keys = @($records.Keys); [Array]::Sort($keys, [System.StringComparer]::Ordinal)
  $byFolder = [ordered]@{}; $noCamera = New-Object System.Collections.Generic.List[string]
  foreach ($key in $keys) {
    $known = $records[$key]
    $full = Join-Path $Resources ($key -replace '/', '\')
    if (-not (Test-Path -LiteralPath $full)) { $problems.Add("no file: $key"); continue }
    if ((Get-Item -LiteralPath $full).Length -ne $known.bytes -or (Get-Sha $full) -ne $known.sha256) { $problems.Add("changed since it was recorded: $key") }
    if ($known.shows -is [string]) { $problems.Add("folder not in the layout of resources\README.md: $key") }
    $isPicture = $known.kind -eq 'pictures' -and [System.IO.Path]::GetExtension($key).ToLower() -in $PictureTypes
    $want = if ($isPicture) { $CommonFields + $PictureFields } else { $CommonFields + 'title' }
    foreach ($field in $want) { if (-not $known.PSObject.Properties[$field] -or (Test-Empty $known.$field)) { $problems.Add("no $field in the record of $key") } }
    foreach ($field in $SourceFields) { if (-not $known.source -or (Test-Empty $known.source.$field)) { $problems.Add("no source $field in the record of $key") } }
    if (-not $isPicture) { continue }
    $folder = $key.Substring(0, $key.LastIndexOf('/'))
    if (-not $byFolder.Contains($folder)) { $byFolder[$folder] = New-Object System.Collections.Generic.List[string] }
    if ($known.angle -ne $NoAngle) { $byFolder[$folder].Add(("$($known.angle) $($known.light)" -replace '^edge ', 'corner ')) }
    if ($known.camera -eq $NotKnown) { $noCamera.Add($key) }
  }
  "$($files.Count) files, $($records.Count) records, $($problems.Count) problem(s)"
  foreach ($problem in $problems) { "  PROBLEM $problem" }
  "angles each picture folder has and lacks (rule 11; a missing angle is listed, never faked):"
  foreach ($folder in $byFolder.Keys) {
    $wanted = foreach ($angle in $Angles) {
      if ($angle -ne 'top' -or @($folder -split '/' | Where-Object { $_ -in $TopOnlyUnder }).Count) { foreach ($light in $Lights) { "$angle $light" } }
    }
    $has = @($wanted | Where-Object { $byFolder[$folder].Contains($_) })
    $lacks = @($wanted | Where-Object { $_ -notin $has })
    $alsoHas = @($byFolder[$folder] | Where-Object { $_ -notin $wanted } | Sort-Object -Unique)   # e.g. a top view of paving
    "  ${folder}: has $(if ($has.Count) { $has -join ', ' } else { 'none named' }); lacks $($lacks -join ', ')$(if ($alsoHas.Count) { '; also has ' + ($alsoHas -join ', ') + ' (not asked for here)' })"
  }
  "pictures with no camera record, so not shown to be a camera photo ($($noCamera.Count)):"
  foreach ($picture in $noCamera) { "  $picture" }
  if ($problems.Count) { exit 1 }
}

function Invoke-List {
  $records = Read-Records
  [string[]]$keys = @($records.Keys); [Array]::Sort($keys, [System.StringComparer]::Ordinal)
  $out = New-Object System.Collections.Generic.List[string]
  $out.Add("# Everything in resources ($($keys.Count) files)")
  $out.Add('')
  $out.Add("Made by devops/tools/resources-tool.ps1 from resources/sources.json on $((Get-Date).ToString('yyyy-MM-dd HH:mm')). Never edit this list; run the tool again.")
  $folder = ''
  foreach ($key in $keys) {
    $known = $records[$key]
    $here = $key.Substring(0, $key.LastIndexOf('/'))
    if ($here -ne $folder) {
      $folder = $here
      $inFolder = @($keys | Where-Object { $_.Substring(0, $_.LastIndexOf('/')) -eq $here }).Count
      $out.Add(''); $out.Add("## $folder ($inFolder)")
    }
    $name = $key.Substring($key.LastIndexOf('/') + 1)
    $from = if ($known.source.page -ne $NotKnown) { $known.source.page } else { $known.source.address }
    if ($known.PSObject.Properties['pixels']) {
      $out.Add("- $name - $($known.angle), $($known.light); $($known.pixels); camera: $($known.camera); licence: $($known.source.licence); by $($known.source.author); from $from")
    } else {
      $out.Add("- $name - $($known.title); from $from")
    }
  }
  New-Item -ItemType Directory -Force -Path (Split-Path $ListOut -Parent) | Out-Null
  [System.IO.File]::WriteAllText($ListOut, (($out -join "`n") + "`n"), (New-Object System.Text.UTF8Encoding($false)))
  "list of $($keys.Count) files -> $ListOut"
}

$Layout = Read-Layout
switch ($Action) {
  'add' { Invoke-Add }
  'register' { Invoke-Register }
  'check' { Invoke-Check }
  'list' { Invoke-List }
  'forget' { Invoke-Forget }
  'describe' { Invoke-Describe }
  'surfaces' { Invoke-Surfaces }
}
