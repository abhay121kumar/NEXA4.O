# e3-fetch.ps1 - the material catalogue's downloads (E3), approved by the owner on 2026-11-05 ("Allow the 12 free
# material downloads, with the 2 GB limit"): each chosen ambientCG asset's 2K JPG set is fetched once with curl.exe,
# its size and sha256 recorded, unpacked beside the zip, and the licence page named. The total stops at the cap.
#   powershell -File e3-fetch.ps1 -List <file: one "<name> <assetId>" per line> [-CapMB 2048]
# Everything lands under third_party/ai_agent_debugging/scratch/five-views/materials/<assetId>/ (git-ignored).
param([Parameter(Mandatory = $true)][string]$List, [int]$CapMB = 2048)
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$M = "$Root\third_party\ai_agent_debugging\scratch\five-views\materials"
$log = "$M\fetch.log"
New-Item -ItemType Directory -Force -Path $M | Out-Null
function Log([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $log -Value $line -Encoding utf8 }
$total = 0
$records = @()
foreach ($line in (Get-Content -LiteralPath $List | Where-Object { $_.Trim() -ne '' -and -not $_.Trim().StartsWith('#') })) {
  $parts = $line.Trim() -split '\s+'
  $name = $parts[0]; $id = $parts[1]
  $dir = "$M\$id"
  New-Item -ItemType Directory -Force -Path $dir | Out-Null
  $zip = "$dir\$id`_2K-JPG.zip"
  $url = "https://ambientcg.com/get?file=$id`_2K-JPG.zip"
  if (-not (Test-Path -LiteralPath $zip)) {
    if ($total -ge $CapMB * 1MB) { Log "CAP reached before $id; not fetched"; continue }
    Log "fetch $name = $id from $url"
    & curl.exe -sS -L --max-time 600 --max-filesize ([int64]($CapMB * 1MB) - $total) -A 'nexa4d-five-views-experiment' -o $zip $url
    if (-not (Test-Path -LiteralPath $zip)) { Log "FAILED $id (no file)"; continue }
  } else { Log "have $id already" }
  $size = (Get-Item -LiteralPath $zip).Length
  $total += $size
  $sha = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
  Log ("{0}: {1} bytes sha256 {2}; total so far {3:n1} MB" -f $id, $size, $sha, ($total / 1MB))
  if ($size -lt 100000) { Log "SUSPICIOUS size for $id (an error page?)"; Get-Content -LiteralPath $zip -TotalCount 3 | ForEach-Object { Log "  $_" } }
  else {
    try { Expand-Archive -LiteralPath $zip -DestinationPath "$dir\maps" -Force; $maps = (Get-ChildItem -LiteralPath "$dir\maps" -File | Select-Object -ExpandProperty Name) -join ', '; Log "  maps: $maps" } catch { Log ("  unpack failed: " + $_.Exception.Message) }
  }
  $records += [pscustomobject]@{ name = $name; asset = $id; url = $url; bytes = $size; sha256 = $sha; licence = 'CC0 1.0 (ambientCG: every asset is published under CC0)'; licence_page = 'https://ambientcg.com/license'; asset_page = "https://ambientcg.com/view?id=$id"; fetched = (Get-Date -Format 'yyyy-MM-ddTHH:mm:ssK') }
}
# the record is MERGED into the one on disk (2026-11-05 23:18, mistake 182: one run for one new set replaced the record
# of the eleven sets fetched before it); an asset fetched again replaces its own entry only
$kept = @()
if (Test-Path -LiteralPath "$M\downloads.json") {
  try { $kept = @((Get-Content -LiteralPath "$M\downloads.json" -Raw -Encoding utf8 | ConvertFrom-Json) | Where-Object { $_ -ne $null }) } catch { Log ("the record on disk could not be read, so it is rewritten: " + $_.Exception.Message) }
  $newIds = @($records | ForEach-Object { $_.asset })
  $kept = @($kept | Where-Object { $newIds -notcontains $_.asset })
}
$all = @($kept) + @($records)
ConvertTo-Json -InputObject $all -Depth 3 | Set-Content -LiteralPath "$M\downloads.json" -Encoding utf8
Log ("done: {0} assets this run, {1:n1} MB; record $M\downloads.json now holds {2} assets" -f $records.Count, ($total / 1MB), $all.Count)
