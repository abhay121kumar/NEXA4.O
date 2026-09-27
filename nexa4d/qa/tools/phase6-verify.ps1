# Phase 6 automated verification gate: progressive 4D synthesis.
# Roadmap checkpoints:
#   - first meaningful preview appears within the specified workload limit
#   - refinement preserves entity identity
#   - user edits made during generation are not overwritten
#   - failed providers do not destroy completed work
# The tier limits come from the contract, not from this script: workload_tiers.T1..T4.first_visible_coarse_result_s.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$build = Join-Path $Root 'builds\windows-x64\release'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $Root "docs\results\PHASE6-VERIFICATION-$stamp.json"
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); checkpoints = [ordered]@{}; failures = @() }
function Gate([string]$name, [bool]$ok, [string]$evidence) {
  $R.checkpoints[$name] = [ordered]@{ pass = $ok; evidence = $evidence }
  if (-not $ok) { $R.failures += $name }
  "$(if ($ok) {'PASS'} else {'FAIL'}) $name"
}

# the whole suite runs, because synthesis changed a lower layer (a new transaction operation)
Push-Location $build
$null = & ctest --output-on-failure 2>&1
$ctestExit = $LASTEXITCODE
Pop-Location
foreach ($f in 'unit-creation', 'unit-transactions') {
  if (-not (Test-Path (Join-Path $build "results\$f.json"))) { "missing $f.json"; exit 1 }
}
$CR = Get-Content -LiteralPath (Join-Path $build 'results\unit-creation.json') -Raw | ConvertFrom-Json
$TX = Get-Content -LiteralPath (Join-Path $build 'results\unit-transactions.json') -Raw | ConvertFrom-Json
$names = @{}; foreach ($row in $CR.checks) { $names[$row.name] = $row.pass }
$controls = @{}; foreach ($row in $CR.detection_controls) { $controls[$row.name] = $row.went_red_as_expected }
$txn = @{}; foreach ($row in $TX.checks) { $txn[$row.name] = $row.pass }
$txnControls = @{}; foreach ($row in $TX.detection_controls) { $txnControls[$row.name] = $row.went_red_as_expected }
$allPass = ($CR.summary.fail -eq 0) -and ($CR.summary.detection_failures -eq 0) -and ($TX.summary.fail -eq 0) -and ($TX.summary.detection_failures -eq 0) -and ($ctestExit -eq 0)
$R.suite = [ordered]@{
  ctest_exit = $ctestExit
  creation = [ordered]@{ checks = $CR.summary.checks; pass = $CR.summary.pass; fail = $CR.summary.fail; controls = $CR.summary.controls; detection_failures = $CR.summary.detection_failures }
  transactions = [ordered]@{ checks = $TX.summary.checks; pass = $TX.summary.pass; fail = $TX.summary.fail; detection_failures = $TX.summary.detection_failures }
  all_pass = $allPass
}

$contract = Get-Content -LiteralPath (Join-Path $Root 'docs\specifications\NEXA-4D-CREATION-CONTRACT-v0.3.json') -Raw | ConvertFrom-Json
$tightest = [double]$contract.workload_tiers.T1.first_visible_coarse_result_s
$previewMs = [double]$CR.timings_ms.first_preview_ms
Gate 'CP1_first_preview_within_the_workload_limit' `
  ($allPass -and $names['P6_1_first_stage_produces_something_visible'] -and $names['P6_2_first_preview_within_the_tightest_tier_limit'] -and $names['P6_3_first_preview_is_coarse_not_final'] -and ($previewMs -le ($tightest * 1000))) `
  ("first coarse result in " + $previewMs + " ms against the tightest contract limit of " + $tightest + " s; the preview is one coarse box, not the finished thing")

Gate 'CP2_refinement_preserves_entity_identity' `
  ($allPass -and $names['P6_5_refinement_preserves_entity_identity'] -and $names['P6_7_real_geometry_replaced_the_coarse_box'] -and $names['P6_6_structure_matches_the_plan']) `
  'every plan key kept the id it was given, the part count did not change during refinement, and the coarse shape was replaced in the same component rather than by a new one'

Gate 'CP3_user_edits_during_generation_are_not_overwritten' `
  ($allPass -and $names['P6_10_user_edit_during_generation_is_not_overwritten'] -and $names['P6_11_unprotected_properties_are_still_refined'] -and $names['P6_12_the_skip_is_recorded_not_silent'] -and $controls['F6_1_without_protection_the_edit_would_be_lost']) `
  'a value the person changed mid-generation survived; neighbouring values were still refined; the skip was counted; and with the protection removed the same value was overwritten, so the protection is what saved it'

Gate 'CP4_a_failed_provider_does_not_destroy_completed_work' `
  ($allPass -and $controls['F6_2_a_failed_stage_is_reported_with_its_cause'] -and $names['P6_13_completed_work_survives_a_failed_stage'] -and $names['P6_14_a_failed_stage_is_not_marked_done']) `
  'an injected provider failure left the world content hash unchanged, reported its cause, and did not mark the stage done'

Gate 'CP5_synthesis_can_be_resumed' `
  ($allPass -and $names['P6_15_resume_completes_the_remaining_stages'] -and $names['P6_16_resume_creates_nothing_twice'] -and $names['P6_17_resumed_state_kept_the_identities_it_already_had']) `
  'state written out and read back completed the remaining stages, created nothing twice, and kept the identities already assigned'

Gate 'CP6_all_nine_stages_exist_and_run_in_order' `
  ($allPass -and $names['P6_4_all_nine_stages_complete'] -and $names['P6_8_materials_constraints_behaviour_and_state_all_arrived'] -and $names['P6_9_links_between_parts_exist'] -and $names['P6_18_stages_with_nothing_to_do_are_skipped_cleanly']) `
  'nine stages recorded in order; materials, limits, motion, starting state and links all present at the end; stages with nothing to do were skipped rather than failed'

Gate 'CP7_the_new_transaction_operation_is_covered' `
  ($allPass -and $txn['txn.set_component_property_by_type_refines_in_place'] -and $txn['txn.by_type_refinement_undoes_exactly'] -and $txn['txn.rejected_by_type_refinement_changed_nothing'] -and $txnControls['txn.control_refining_an_absent_component_type_is_rejected']) `
  'refining a component by type keeps the same component, undoes exactly, and is rejected when the entity has no component of that type'

$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools\validation\check-dependencies.ps1') -Root $Root
Gate 'CP8_dependency_direction_still_one_way' ($LASTEXITCODE -eq 0) (($dep | Select-Object -First 1) -as [string])

# creation must not reach into the runtime: it hands change sets to a sink
$creationFiles = Get-ChildItem -LiteralPath (Join-Path $Root 'libs\creation') -Recurse -File -Include *.hpp
$leaks = @()
foreach ($f in $creationFiles) {
  $t = Get-Content -LiteralPath $f.FullName -Raw
  foreach ($forbidden in 'nexa/runtime', 'WorldKernel', 'JobScheduler', 'std::thread') { if ($t -like "*$forbidden*") { $leaks += ($f.Name + ' -> ' + $forbidden) } }
}
Gate 'CP9_synthesis_does_not_depend_on_the_runtime' ($leaks.Count -eq 0) `
  ("change sets go to a sink; the library names no kernel, no scheduler and no thread across " + $creationFiles.Count + ' file(s)')

$R.verdict = if ($R.failures.Count -eq 0) { 'PHASE 6 PASS' } else { 'PHASE 6 FAIL' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
