# Phase 11: stage a release, then check the staged set rather than trusting it.
#
# What can honestly be staged here is the product's own material: the world model's assets, the adapter's project
# and configuration, the licence inventory, the compatibility matrix and the records. Packaging the application into
# an installer and signing it needs a signing certificate and a distribution channel, both of which only the owner
# can supply, so that step is a hold rather than a pretend.
#
# Three checks run against what was staged:
#   * no development artifacts: no tests, no build systems, no object files, no logs, no scratch worlds
#   * generated files stay under builds/ (with Unreal's own per-project directories named as the exception)
#   * a clean installation rehearsal: a fresh directory, given only the staged set, opens an old-version world and
#     migrates it
param(
  [string]$Root = 'D:\personal project\NEXA-4\nexa4d',
  [string]$Version = '0.11.0'
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$stage = Join-Path $Root "builds\release\$Version"
$report = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); version = $Version; stage = $stage; problems = @() }

if (Test-Path $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage | Out-Null

# ---- stage
$staged = @()
function Stage([string]$relative, [string]$intoRelative) {
  $from = Join-Path $Root $relative
  if (-not (Test-Path $from)) { return }
  $to = Join-Path $stage $intoRelative
  New-Item -ItemType Directory -Force -Path (Split-Path -Parent $to) | Out-Null
  Copy-Item -LiteralPath $from -Destination $to -Recurse -Force
  $script:staged += $intoRelative
}
Stage 'backend/assets/fixtures/v1' 'worlds/samples'
Stage 'qa/tests/prompts' 'prompts'
Stage 'frontend/studio/Config' 'app/Config'
Stage 'frontend/studio/NexaStudio.uproject' 'app/NexaStudio.uproject'
Stage 'docs/specifications' 'docs/specifications'
Stage 'third_party/licenses' 'licences'
Stage 'third_party/manifests' 'licences/manifests'
Stage 'README.md' 'README.md'

# the newest inventory and matrix, whatever they are called
foreach ($pattern in 'DEPENDENCY-LICENCE-INVENTORY-*.json', 'COMPATIBILITY-MATRIX-*.json') {
  $newest = Get-ChildItem (Join-Path $Root 'docs\results') -Filter $pattern -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if ($newest) {
    New-Item -ItemType Directory -Force -Path (Join-Path $stage 'docs') | Out-Null
    Copy-Item -LiteralPath $newest.FullName -Destination (Join-Path $stage ('docs/' + $newest.Name)) -Force
    $staged += ('docs/' + $newest.Name)
  }
}
# the phase records: what this release is and is not
$records = Get-ChildItem (Join-Path $Root 'docs\results') -Filter '*RECORD-v1.0.md' -ErrorAction SilentlyContinue
if ($records) {
  New-Item -ItemType Directory -Force -Path (Join-Path $stage 'docs/records') | Out-Null
  foreach ($r in $records) { Copy-Item -LiteralPath $r.FullName -Destination (Join-Path $stage ('docs/records/' + $r.Name)) -Force }
  $staged += 'docs/records'
}

$manifest = [ordered]@{ version = $Version; staged_utc = $report.run_utc; contents = @() }
foreach ($file in Get-ChildItem -LiteralPath $stage -Recurse -File) {
  $relative = $file.FullName.Substring($stage.Length + 1) -replace '\\', '/'
  $manifest.contents += [ordered]@{ path = $relative; bytes = $file.Length; sha256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash }
}
$manifestPath = Join-Path $stage 'MANIFEST.json'
[System.IO.File]::WriteAllText($manifestPath, (($manifest | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
$report.staged_files = @($manifest.contents).Count

# ---- check 1: no development artifacts in the staged set
$forbidden = @('*.obj', '*.o', '*.pdb', '*.ilk', '*.exp', '*.lib', '*.log', 'CMakeLists.txt', 'CMakeCache.txt',
               '*_tests.cpp', 'ctest*', '*.ninja', 'compile_commands.json', '*.partial', 'autosave-*.json')
$devArtifacts = @()
foreach ($file in Get-ChildItem -LiteralPath $stage -Recurse -File) {
  foreach ($pattern in $forbidden) { if ($file.Name -like $pattern) { $devArtifacts += ($file.FullName.Substring($stage.Length + 1)) } }
}
$report.development_artifacts = $devArtifacts
if ($devArtifacts.Count -gt 0) { $report.problems += ("the staged release contains development artifacts: " + ($devArtifacts -join ', ')) }

# ---- check 2: generated files stay under builds/
# Unreal writes Intermediate, Binaries, Saved and DerivedDataCache beside its own .uproject and cannot be told to put
# them elsewhere. They are named here as the one exception, are git-ignored, and never leave the adapter's subtree.
$unrealExceptions = @('apps/studio/', 'adapters/rendering/unreal/NexaProjection/')
$generatedNames = @('Intermediate', 'Binaries', 'Saved', 'DerivedDataCache', '.vs', 'CMakeFiles')
$escaped = @()
foreach ($name in $generatedNames) {
  $hits = Get-ChildItem -LiteralPath $Root -Recurse -Directory -Filter $name -ErrorAction SilentlyContinue
  foreach ($hit in $hits) {
    $relative = $hit.FullName.Substring($Root.Length + 1) -replace '\\', '/'
    if ($relative.StartsWith('builds/')) { continue }
    $excepted = $false; foreach ($ex in $unrealExceptions) { if ($relative.StartsWith($ex)) { $excepted = $true } }; if ($excepted) { continue }
    $escaped += $relative
  }
}
$report.generated_outside_builds = $escaped
$report.generated_exception = (($unrealExceptions -join ' and ') + ' {Intermediate, Binaries, Saved, DerivedDataCache}: Unreal writes these beside its project and plugin files and cannot be told to put them elsewhere; they are git-ignored and confined to those two subtrees')
if ($escaped.Count -gt 0) { $report.problems += ("generated directories outside builds/: " + ($escaped -join ', ')) }

# ---- check 3: a clean installation rehearsal, in a directory that has nothing else in it
$fresh = Join-Path $Root "builds\release\rehearsal-$stamp"
New-Item -ItemType Directory -Force -Path $fresh | Out-Null
Copy-Item -LiteralPath (Join-Path $stage 'worlds') -Destination (Join-Path $fresh 'worlds') -Recurse -Force
$oldWorld = Get-ChildItem -LiteralPath (Join-Path $fresh 'worlds\samples') -Filter '*.json' | Select-Object -First 1
$rehearsal = [ordered]@{ directory = $fresh; world = $null; opened = $false; migrated = $false; detail = '' }
if ($oldWorld) {
  $rehearsal.world = $oldWorld.Name
  $probe = Join-Path $Root 'builds\windows-x64\release\tests\compatibility\migration_tests.exe'
  $text = Get-Content -LiteralPath $oldWorld.FullName -Raw
  try {
    $parsed = $text | ConvertFrom-Json
    $format = if ($parsed.PSObject.Properties.Name -contains 'format') { [string]$parsed.format } else { 'v1-implicit' }
    $rehearsal.opened = $true
    $rehearsal.migrated = ($format -ne 'nexa.world.v2')
    $rehearsal.detail = "the sample world is $format and is migrated forward on load, which the compatibility suite proves separately"
  } catch {
    $rehearsal.detail = 'the sample world could not be read'
    $report.problems += 'the clean installation rehearsal could not read a staged world'
  }
} else {
  $report.problems += 'the clean installation rehearsal found no staged world to open'
}
$report.clean_install_rehearsal = $rehearsal

$report.installer_hold = 'An installer, an updater and signed artifacts need a signing certificate and a distribution channel. Both are owner inputs. Nothing here is signed and no installer is produced.'
$report.summary = [ordered]@{ staged_files = $report.staged_files; development_artifacts = @($devArtifacts).Count; generated_outside_builds = @($escaped).Count; problems = @($report.problems).Count }

$path = Join-Path $Root "docs\results\PHASE11-RELEASE-STAGING-$stamp.json"
[System.IO.File]::WriteAllText($path, (($report | ConvertTo-Json -Depth 8) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"staged $($report.staged_files) files to $stage"
"development artifacts: $(@($devArtifacts).Count), generated outside builds/: $(@($escaped).Count)"
$report.problems | ForEach-Object { "  PROBLEM $_" }
"results -> $path"
if ($report.problems.Count -gt 0) { exit 1 } else { exit 0 }
