# Phase 5 automated verification gate: generic creation planner.
# Roadmap checkpoints:
#   - the same planner handles furniture, rooms, mechanisms and anatomy fixtures
#   - no category switch statement controls the main pipeline
#   - unsupported capabilities are identified precisely
#   - plans can be inspected and resumed
# The category-logic checkpoint is checked against the source of the planning pipeline itself, because that is where
# the property lives: the registry must never branch on what the thing is.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$build = Join-Path $Root 'builds\windows-x64\release'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $Root "docs\results\PHASE5-VERIFICATION-$stamp.json"
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); checkpoints = [ordered]@{}; failures = @() }
function Gate([string]$name, [bool]$ok, [string]$evidence) {
  $R.checkpoints[$name] = [ordered]@{ pass = $ok; evidence = $evidence }
  if (-not $ok) { $R.failures += $name }
  "$(if ($ok) {'PASS'} else {'FAIL'}) $name"
}

Push-Location $build
$null = & ctest --output-on-failure -R 'unit_planning' 2>&1
$ctestExit = $LASTEXITCODE
Pop-Location
$resultPath = Join-Path $build 'results\unit-planning.json'
if (-not (Test-Path $resultPath)) { "no unit-planning.json produced"; exit 1 }
$J = Get-Content -LiteralPath $resultPath -Raw | ConvertFrom-Json
$names = @{}; foreach ($c in $J.checks) { $names[$c.name] = $c.pass }
$controls = @{}; foreach ($c in $J.detection_controls) { $controls[$c.name] = $c.went_red_as_expected }
$allPass = ($J.summary.fail -eq 0) -and ($J.summary.detection_failures -eq 0) -and ($ctestExit -eq 0)

Gate 'CP1_one_planner_serves_unrelated_domains' `
  ($allPass -and $names['P5_4_one_registry_plans_furniture_rooms_mechanisms_and_anatomy']) `
  'one registry produced valid plans for a chair, a classroom, an engine and a skeleton, selecting a different capability provider for each'

Gate 'CP2_provider_selection_is_by_declared_suitability' `
  ($allPass -and $names['P5_1_highest_suitability_provider_selected'] -and $names['P5_2_plan_preserves_purpose'] -and $names['P5_3_plan_has_strategy_and_semantic_entity']) `
  'the most suitable provider is chosen, the requested purpose survives into the plan, and the plan states a construction strategy'

# no category logic in the pipeline: the registry and the plan type must not branch on subject or category text
$pipeline = Get-ChildItem -LiteralPath (Join-Path $Root 'libs\planning') -Recurse -File -Include *.hpp
$categoryLogic = @()
foreach ($f in $pipeline) {
  $lines = Get-Content -LiteralPath $f.FullName
  for ($i = 0; $i -lt $lines.Count; $i++) {
    $l = $lines[$i]
    if ($l -match '^\s*//') { continue }
    if ($l -match '\bswitch\s*\(') { $categoryLogic += ($f.Name + ':' + ($i + 1) + ' switch statement in the planning pipeline') }
    if ($l -match '(subject|category|semantic_type)\s*==\s*"') { $categoryLogic += ($f.Name + ':' + ($i + 1) + ' branches on a hard-coded category') }
    foreach ($word in 'furniture', 'chair', 'room', 'classroom', 'engine', 'anatomy', 'skeleton', 'building', 'vehicle') {
      if ($l -match ('"' + $word + '"')) { $categoryLogic += ($f.Name + ':' + ($i + 1) + ' names the domain "' + $word + '" in the pipeline') }
    }
  }
}
Gate 'CP3_no_category_switch_controls_the_pipeline' ($categoryLogic.Count -eq 0) `
  ("scanned " + $pipeline.Count + " planning source files: no switch statement, no comparison against a hard-coded category, no domain word")

Gate 'CP4_unsupported_capabilities_are_named_precisely' `
  ($allPass -and $controls['F5_1_no_provider_returns_exact_limitation'] -and $controls['F5_3_unsupported_request_is_named_precisely'] -and $controls['F5_2_invalid_provider_plan_rejected']) `
  'an unsupported request returns CAPABILITY_UNAVAILABLE with detail rather than a partial plan, and a provider that returns an invalid plan is rejected with INVALID_CREATION_PLAN'

Gate 'CP5_plans_can_be_inspected_and_resumed' `
  ($allPass -and $names['P5_5_plan_survives_a_write_and_read_round_trip'] -and $names['P5_6_plan_can_be_read_by_a_person'] -and $names['P5_7_resuming_skips_finished_work'] -and $names['P5_8_progress_survives_a_write_and_read_round_trip'] -and $controls['F5_4_no_progress_means_all_work_remains']) `
  'a plan round-trips through storage unchanged and validates, reads as ordinary lines, and progress determines exactly the work that remains'

$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools\validation\check-dependencies.ps1') -Root $Root
Gate 'CP6_dependency_direction_still_one_way' ($LASTEXITCODE -eq 0) (($dep | Select-Object -First 1) -as [string])

$R.verdict = if ($R.failures.Count -eq 0) { 'PHASE 5 PASS' } else { 'PHASE 5 FAIL' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
