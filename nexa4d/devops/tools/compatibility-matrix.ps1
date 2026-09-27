# Phase 11: the compatibility matrix, measured rather than asserted.
#
# It records the machine this software has actually been proven on, the versions of everything involved, and which
# phase gates passed here. One row per configuration: this repository has been run on one, and the matrix says so
# rather than implying a range of supported hardware nobody has tested.
param(
  [string]$Root = 'D:\personal project\NEXA-4\nexa4d',
  [string]$UE = 'E:\dekstop application\software\UE_5.8',
  [string]$Toolchain = 'D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit'
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')

$os = Get-CimInstance Win32_OperatingSystem
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$gpus = @(Get-CimInstance Win32_VideoController | ForEach-Object { [ordered]@{ name = [string]$_.Name; driver = [string]$_.DriverVersion; memory_mb = [int]([math]::Round($_.AdapterRAM / 1MB)) } })
$ramGb = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 1)

$engineVersion = 'not present'
$buildVersion = Join-Path $UE 'Engine\Build\Build.version'
if (Test-Path $buildVersion) {
  $bv = Get-Content -LiteralPath $buildVersion -Raw | ConvertFrom-Json
  $engineVersion = "$($bv.MajorVersion).$($bv.MinorVersion).$($bv.PatchVersion)"
}
$gxx = Join-Path $Toolchain 'bin\g++.exe'
$compiler = if (Test-Path $gxx) { [string](& $gxx --version | Select-Object -First 1) } else { 'not present' }

# which gates have passed on this configuration, read from the newest verification file of each phase
$gates = [ordered]@{}
foreach ($phase in 'PF0', 'PHASE1A', 'PHASE2', 'PHASE3', 'PHASE4', 'PHASE5', 'PHASE6', 'PHASE7', 'PHASE8', 'PHASE9', 'PHASE10', 'PHASE11') {
  $newest = Get-ChildItem (Join-Path $Root 'docs\results') -Filter "$phase-VERIFICATION-*.json" -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if (-not $newest) { continue }
  $J = Get-Content -LiteralPath $newest.FullName -Raw | ConvertFrom-Json
  $gates[$phase] = [ordered]@{ verdict = [string]$J.verdict; source = $newest.Name; run_utc = [string]$J.run_utc }
}

# and the measured frame performance per synthesised world, if the breadth frame run has been done here
$frames = Get-ChildItem (Join-Path $Root 'docs\results') -Filter 'PHASE9-FRAMES-*.json' -ErrorAction SilentlyContinue |
  Sort-Object LastWriteTime -Descending | Select-Object -First 1
$framesRows = @()
if ($frames) {
  $F = Get-Content -LiteralPath $frames.FullName -Raw | ConvertFrom-Json
  foreach ($run in $F.runs) { $framesRows += [ordered]@{ world = [string]$run.category; frame_ms_p95 = $run.frame_ms_p95; frame_ms_max = $run.frame_ms_max; actors = $run.actors_at_end } }
}

$matrix = [ordered]@{
  schema = 'nexa.compatibility-matrix.v1'
  run_utc = (Get-Date).ToUniversalTime().ToString('o')
  note = 'One row: the configuration this software has actually been run and gated on. Nothing here is a claim about untested hardware.'
  configurations = @(
    [ordered]@{
      role = 'development and verification machine, also the contract minimum profile'
      os = [string]$os.Caption
      os_build = [string]$os.BuildNumber
      cpu = [string]$cpu.Name
      cores = [int]$cpu.NumberOfCores
      threads = [int]$cpu.NumberOfLogicalProcessors
      ram_gb = $ramGb
      gpus = $gpus
      engine = $engineVersion
      compiler = $compiler
      renderer = 'Direct3D 12, shader model 5 feature level'
      gates = $gates
      frame_performance = $framesRows
    }
  )
  untested = @(
    'discrete GPUs of any kind',
    'any Windows build other than the one above',
    'Linux and macOS: the core is portable C++20 but has never been built or run there',
    'any Unreal Engine version other than the one above'
  )
}
$path = Join-Path $Root "docs\results\COMPATIBILITY-MATRIX-$stamp.json"
[System.IO.File]::WriteAllText($path, (($matrix | ConvertTo-Json -Depth 8) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"configuration: $([string]$cpu.Name), $ramGb GB, $($gpus.Count) display adapter(s), engine $engineVersion"
"gates recorded: $(@($gates.Keys).Count)"
"results -> $path"
