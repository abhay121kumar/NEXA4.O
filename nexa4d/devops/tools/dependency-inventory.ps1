# Phase 11: the dependency and licence inventory, generated rather than maintained by hand.
#
# It walks what the product actually depends on: vendored source under third_party, the repo-resident build
# toolchain, and the engine the adapter is built against. Every vendored component must have a licence file, and
# anything vendored without one fails the inventory. Versions are read from the files, not typed in here.
param(
  [string]$Root = 'D:\personal project\NEXA-4\nexa4d',
  [string]$UE = 'E:\dekstop application\software\UE_5.8',
  [string]$Toolchain = 'D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit'
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$report = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); components = @(); problems = @() }

# ---- vendored source
$vendorDir = Join-Path $Root 'third_party'
$licenceDir = Join-Path $vendorDir 'licenses'
$vendored = Get-ChildItem -LiteralPath $vendorDir -File | Where-Object { $_.Extension -in '.hpp', '.h', '.c', '.cpp' }
foreach ($file in $vendored) {
  $version = 'unknown'
  $head = @(Get-Content -LiteralPath $file.FullName -TotalCount 40 -ErrorAction SilentlyContinue | ForEach-Object { [string]$_ })
  foreach ($line in $head) {
    if ($line -match 'version\s+([0-9]+\.[0-9]+\.[0-9]+)') { $version = $Matches[1]; break }
    if ($line -match '([0-9]+\.[0-9]+\.[0-9]+)') { $version = $Matches[1] }
  }
  $stem = $file.BaseName
  $licence = Get-ChildItem -LiteralPath $licenceDir -File -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -like "*$stem*" -or $_.Name -like '*json*' -and $stem -like '*json*' } | Select-Object -First 1
  $row = [ordered]@{
    component = $file.Name
    kind = 'vendored source'
    version = $version
    path = $file.FullName.Substring($Root.Length + 1) -replace '\\', '/'
    bytes = $file.Length
    licence_file = if ($licence) { $licence.Name } else { $null }
    licence = if ($licence) { (($licence.BaseName -split '-')[-1]) } else { 'MISSING' }
  }
  if (-not $licence) { $report.problems += ($file.Name + ' is vendored with no licence file under third_party/licenses') }
  $report.components += $row
}

# ---- build toolchain, repo-resident
if (Test-Path $Toolchain) {
  $versionFile = Join-Path $Toolchain 'VERSION.txt'
  $gxx = Join-Path $Toolchain 'bin\g++.exe'
  $gccVersion = 'unknown'
  if (Test-Path $gxx) { $gccVersion = [string](& $gxx --version | Select-Object -First 1) }
  $cmake = Join-Path $Toolchain 'bin\cmake.exe'
  $cmakeVersion = if (Test-Path $cmake) { [string](& $cmake --version | Select-Object -First 1) } else { 'not present' }
  $ninja = Join-Path $Toolchain 'bin\ninja.exe'
  $ninjaVersion = if (Test-Path $ninja) { [string](& $ninja --version | Select-Object -First 1) } else { 'not present' }
  $licences = @(Get-ChildItem -LiteralPath $Toolchain -File | Where-Object { $_.Name -match '(?i)copying|licen' } | ForEach-Object { [string]$_.Name })
  $report.components += [ordered]@{
    component = 'w64devkit toolchain'
    kind = 'build tool, repo-resident'
    version = if (Test-Path $versionFile) { [string]((Get-Content -LiteralPath $versionFile -Raw).Trim()) } else { 'unknown' }
    path = $Toolchain
    compiler = $gccVersion
    cmake = $cmakeVersion
    ninja = $ninjaVersion
    licence_file = ($licences -join ', ')
    licence = if ($licences.Count -gt 0) { 'included with the toolchain' } else { 'MISSING' }
  }
  if ($licences.Count -eq 0) { $report.problems += 'the build toolchain carries no licence file' }
} else {
  $report.problems += 'the repo-resident toolchain is not present'
}

# ---- the engine the adapter is built against, not redistributed by us
if (Test-Path $UE) {
  $buildVersion = Join-Path $UE 'Engine\Build\Build.version'
  $engineVersion = 'unknown'
  if (Test-Path $buildVersion) {
    $bv = Get-Content -LiteralPath $buildVersion -Raw | ConvertFrom-Json
    $engineVersion = "$($bv.MajorVersion).$($bv.MinorVersion).$($bv.PatchVersion)"
  }
  $eula = @(Get-ChildItem -LiteralPath $UE -File -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '(?i)eula|licen' } | ForEach-Object { [string]$_.Name })
  $report.components += [ordered]@{
    component = 'Unreal Engine'
    kind = 'engine, installed separately and not redistributed here'
    version = $engineVersion
    path = $UE
    licence_file = ($eula -join ', ')
    licence = 'Unreal Engine EULA, accepted at installation'
  }
}

$report.summary = [ordered]@{
  components = @($report.components).Count
  vendored = @($report.components | Where-Object { $_.kind -eq 'vendored source' }).Count
  missing_licences = @($report.components | Where-Object { $_.licence -eq 'MISSING' }).Count
  problems = @($report.problems).Count
}
$path = Join-Path $Root "docs\results\DEPENDENCY-LICENCE-INVENTORY-$stamp.json"
[System.IO.File]::WriteAllText($path, (($report | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"components: $($report.summary.components), vendored: $($report.summary.vendored), missing licences: $($report.summary.missing_licences)"
$report.problems | ForEach-Object { "  PROBLEM $_" }
"results -> $path"
if ($report.problems.Count -gt 0) { exit 1 } else { exit 0 }
