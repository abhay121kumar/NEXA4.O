# Dependency-direction checker (PF-0 rule). Scans every #include in nexa4d source and enforces the
# one-way edges of docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT.md. Exit 0 = clean.
# Includes are classified by the path they name: "nexa/<module>/..." -> module; "json.hpp" -> third_party;
# anything matching Unreal or a model SDK -> forbidden inside backend/libs/.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$allowed = @{
  'foundation'   = @('foundation','third_party')
  'world'        = @('foundation','world')
  'transactions' = @('foundation','world','constraints','transactions')
  'constraints'  = @('foundation','world','constraints')
  'behaviour'    = @('foundation','world','behaviour')
  'runtime'      = @('foundation','world','transactions','constraints','behaviour','runtime')
  'evaluation'   = @('foundation','world','runtime','evaluation')
  'intent'       = @('foundation','world','intent')
  'planning'     = @('foundation','world','intent','planning')
  'creation'     = @('foundation','world','transactions','constraints','behaviour','intent','planning','creation')
  'interaction'  = @('foundation','world','transactions','runtime','intent','planning','creation','interaction')
  # knowledge: what a local model says about a thing, typed and validated. It stands behind everything and
  # depends on foundation alone, so no world, plan or renderer type can ever leak into the model contract.
  'knowledge'    = @('foundation','third_party','knowledge')
  # application: the understanding pipeline and the world planning service. It knows the model seam (intent),
  # knowledge and the planning contracts (capability interfaces, physical system plan); it never includes creation -
  # no concrete provider header - and never an adapter. Providers and adapters are registered by the composition root
  # of whichever application is running (Studio, CLI, a test). Checkpoint N1 exit gate.
  # learning: a small network, its training loop and the examples it learns from (2026-10-19). Foundation only: it
  # knows nothing of homes or sentences; whoever uses it turns their facts into numbers and reads the answer back.
  'learning'     = @('foundation','third_party','learning')
  'application'  = @('foundation','intent','knowledge','planning','learning','third_party','application')
  # revision: a sentence applied to the standing thing as a plan difference, taken back and put back (N8, 2026-10-14).
  # It stands above application and creation and joins them, so that the Studio and the CLI run one change path.
  'revision'     = @('foundation','world','transactions','intent','knowledge','planning','creation','application','third_party','revision')
  # dialogue: the one conversation NEXA holds about a thing, its state and its flow once for every front end (2026-11-06,
  # the owner's ruling "brain should be one"). It stands above revision; a front end includes it and shows what comes back.
  'dialogue'     = @('foundation','world','transactions','intent','knowledge','planning','creation','learning','application','revision','third_party','dialogue')
}
# N1: concrete construction providers are creation's own; the application layer and every other module see them only
# through the registry. Any libs/ module other than creation that includes one has broken the composition boundary.
$concreteProviderHeaders = @('nexa/creation/procedural/', 'nexa/creation/primitive_concept.hpp', 'nexa/creation/motion_behaviours.hpp', 'nexa/creation/standard_providers.hpp', 'nexa/creation/templates/')
$externalForbiddenInLibs = @('Engine/', 'CoreMinimal', 'UObject/', 'Slate', 'Unreal', 'openai', 'anthropic', 'llama', 'pxr/', 'PhysX', 'Jolt', 'bullet')

$violations = @(); $scanned = 0
# Windows PowerShell 5.1 ignores -Include with -LiteralPath, so the source types are kept by their extension here. Until
# 2026-11-11 every file was listed and read whole; once the local model's files (6.8 GB) moved into
# machine-learning/toolchain, reading them exhausted the memory and the check never ended.
$sourceExt = @('.hpp', '.h', '.cpp')
$files = Get-ChildItem -LiteralPath (Join-Path $Root 'backend/libs') -Recurse -File -ErrorAction SilentlyContinue | Where-Object { $sourceExt -contains $_.Extension }
foreach ($f in $files) {
  $rel = $f.FullName.Substring($Root.Length + 1) -replace '\\','/'
  if ($rel -notmatch '^backend/libs/([^/]+)/') { continue }
  $module = $Matches[1]; $scanned++
  $lines = Get-Content -LiteralPath $f.FullName
  for ($i = 0; $i -lt $lines.Count; $i++) {
    $l = $lines[$i]
    if ($l -notmatch '^\s*#\s*include\s*[<"]([^>"]+)[>"]') { continue }
    $inc = $Matches[1]
    foreach ($ext in $externalForbiddenInLibs) { if ($inc -like "*$ext*") { $violations += "$rel`:$($i+1) external include forbidden in libs: $inc" } }
    if ($module -ne 'creation') { foreach ($ph in $concreteProviderHeaders) { if ($inc -like "$ph*") { $violations += "$rel`:$($i+1) $module includes a concrete provider header: $inc" } } }
    $target = $null
    if ($inc -match '^nexa/([^/]+)/') { $target = $Matches[1] }
    elseif ($inc -eq 'json.hpp' -or $inc -match '^nlohmann/') { $target = 'third_party' }
    if ($null -eq $target) { continue }   # standard library
    if (-not $allowed.ContainsKey($module)) { $violations += "$rel`:$($i+1) unknown module '$module'"; continue }
    if ($allowed[$module] -notcontains $target) { $violations += "$rel`:$($i+1) $module -> $target not allowed" }
  }
}
# apps (backend/cli, frontend/studio) and adapters (machine-learning/models, frontend/rendering) may include libs;
# adapters may not include other adapters or apps
$generated = '\\(Intermediate|Binaries|Saved|DerivedDataCache|builds|\.vs)\\'
$files2 = Get-ChildItem -LiteralPath (Join-Path $Root 'backend/cli'), (Join-Path $Root 'machine-learning'), (Join-Path $Root 'frontend') -Recurse -File -ErrorAction SilentlyContinue | Where-Object { ($sourceExt -contains $_.Extension) -and ($_.FullName -notmatch $generated) }
foreach ($f in $files2) {
  $rel = $f.FullName.Substring($Root.Length + 1) -replace '\\','/'; $scanned++
  $lines = Get-Content -LiteralPath $f.FullName
  for ($i = 0; $i -lt $lines.Count; $i++) {
    if ($lines[$i] -notmatch '^\s*#\s*include\s*[<"]([^>"]+)[>"]') { continue }
    $inc = $Matches[1]
    if ($rel -match '^(machine-learning/|frontend/rendering/)' -and $inc -match '^nexa/adapters/') { $violations += "$rel`:$($i+1) adapter includes another adapter: $inc" }
    if ($inc -match '^nexa/apps/') { $violations += "$rel`:$($i+1) module/adapter includes an app: $inc" }
  }
}
"dependency check: files=$scanned violations=$($violations.Count)"
$violations | ForEach-Object { "  VIOLATION $_" }
if ($violations.Count -gt 0) { exit 1 } else { exit 0 }
