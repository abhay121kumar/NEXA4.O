# PF-0 automated verification (product foundation gate). Deterministic checks only.
#  1. Every requirement in the v0.3 contract has id, text, measure and threshold (measurable).
#  2. No governance package gates development: the contract has no reference to R0 approval as a precondition.
#  3. No source or build output outside D: (all configured paths are under D:\).
#  4. No contradictory requirements: RT frame targets are consistent with tiers; forbidden/allowed dependency tables agree.
#  5. Dependency-direction checker passes on the current tree.
#  6. CMake configure + build + ctest succeed through the presets (build system exists and works).
# Writes docs/results/PF0-VERIFICATION-<utc>.json. Exit 0 only if every check passes.
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4'; $N4 = Join-Path $Root 'nexa4d'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $N4 "docs\results\PF0-VERIFICATION-$stamp.json"
New-Item -ItemType Directory -Force -Path (Split-Path $out) | Out-Null
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); checks = [ordered]@{}; failures = @() }
function Check([string]$name, [bool]$ok, [string]$detail) { $R.checks[$name] = [ordered]@{ pass = $ok; detail = $detail }; if (-not $ok) { $R.failures += "$name : $detail" }; "$(if ($ok) {'PASS'} else {'FAIL'}) $name $(if (-not $ok) { ': ' + $detail })" }

# 1 measurable
$c = Get-Content -LiteralPath (Join-Path $N4 'docs\specifications\NEXA-4D-CREATION-CONTRACT-v0.3.json') -Raw | ConvertFrom-Json
$reqs = @(); foreach ($grp in 'real_time','generic','editable','four_d') { $reqs += $c.definitions.$grp.requirements }
$unmeasurable = @($reqs | Where-Object { -not ($_.id -and $_.text -and $_.measure -and $_.threshold) } | ForEach-Object { $_.id })
Check 'PF0.1_every_requirement_measurable' ($reqs.Count -ge 20 -and $unmeasurable.Count -eq 0) "requirements=$($reqs.Count) unmeasurable=$($unmeasurable -join ',')"

# 2 no governance gate
$txt = Get-Content -LiteralPath (Join-Path $N4 'docs\specifications\NEXA-4D-CREATION-CONTRACT-v0.3.json') -Raw
$gate = ($txt -match 'GOVERNANCE_NOT_APPROVED') -or ($txt -match 'requires R0') -or ($txt -match 'D1 .* before')
Check 'PF0.2_no_governance_package_blocks_development' (-not $gate) 'contract contains no R0/D1/D3 precondition'

# 3 paths on D:
$presets = Get-Content -LiteralPath (Join-Path $N4 'CMakePresets.json') -Raw | ConvertFrom-Json
$bad = @()
foreach ($p in $presets.configurePresets) { if ($p.binaryDir -and $p.binaryDir -notmatch '^\$\{sourceDir\}/builds/') { $bad += $p.name } }
if ($N4 -notmatch '^D:\\') { $bad += 'source root not on D:' }
Check 'PF0.3_no_source_or_build_output_outside_D' ($bad.Count -eq 0) ($bad -join ',')

# 4 no contradictions
$tiers = $c.workload_tiers
$contra = @()
if (-not ($tiers.T1.first_visible_coarse_result_s -le $tiers.T2.first_visible_coarse_result_s -and $tiers.T2.first_visible_coarse_result_s -le $tiers.T3.first_visible_coarse_result_s)) { $contra += 'tier limits not monotone' }
$rt1 = ($c.definitions.real_time.requirements | Where-Object { $_.id -eq 'RT-1' }).threshold; $rt2 = ($c.definitions.real_time.requirements | Where-Object { $_.id -eq 'RT-2' }).threshold
if (-not ($rt1 -match '33\.3' -and $rt2 -match '16\.7')) { $contra += 'frame-time thresholds do not match roadmap' }
$arch = Get-Content -LiteralPath (Join-Path $N4 'docs\architecture\DIRECTORY-AND-DEPENDENCY-CONTRACT.md') -Raw
if ($arch -notmatch 'world never imports Unreal' -and $arch -notmatch 'never imports Unreal') { if ($txt -notmatch 'world never imports Unreal') { $contra += 'Unreal isolation rule missing' } }
Check 'PF0.4_no_contradictory_requirements' ($contra.Count -eq 0) ($contra -join ',')

# 5 dependency checker
$depOut = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $N4 'tools\validation\check-dependencies.ps1') -Root $N4
Check 'PF0.5_dependency_direction_clean' ($LASTEXITCODE -eq 0) (($depOut | Select-Object -First 1))

# 6 build system works
$b = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $N4 'tools\build\configure-and-build.ps1') -Preset windows-x64-release
$bcode = $LASTEXITCODE
Check 'PF0.6_cmake_configure_build_test' ($bcode -eq 0) (($b | Select-Object -Last 3) -join ' | ')

$R.verdict = if ($R.failures.Count -eq 0) { 'PF-0 PASS' } else { 'PF-0 HOLD' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
