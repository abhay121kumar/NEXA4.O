# Phase 8 automated verification gate: behaviour, constraints and time.
# Roadmap checkpoints:
#   - a piston assembly operates through time
#   - a building changes across construction or usage states
#   - a body system can be inspected across defined states
#   - a modification can change future behaviour, not only current geometry
# Phase 8 added operations to the transaction layer and an accessor to the world, both of which earlier phases
# depend on, so the world, transaction and compatibility suites are gated here as regression.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$build = Join-Path $Root 'builds\windows-x64\release'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $Root "docs\results\PHASE8-VERIFICATION-$stamp.json"
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); checkpoints = [ordered]@{}; failures = @() }
function Gate([string]$name, [bool]$ok, [string]$evidence) {
  $R.checkpoints[$name] = [ordered]@{ pass = $ok; evidence = $evidence }
  if (-not $ok) { $R.failures += $name }
  "$(if ($ok) {'PASS'} else {'FAIL'}) $name"
}

Push-Location $build
$ctestOutput = & ctest --output-on-failure 2>&1
$ctestExit = $LASTEXITCODE
Pop-Location
$TIME = Get-Content -LiteralPath (Join-Path $build 'results\unit-time.json') -Raw | ConvertFrom-Json
$WORLD = Get-Content -LiteralPath (Join-Path $build 'results\unit-world.json') -Raw | ConvertFrom-Json
$TXN = Get-Content -LiteralPath (Join-Path $build 'results\unit-transactions.json') -Raw | ConvertFrom-Json
$names = @{}; foreach ($row in $TIME.checks) { $names[$row.name] = $row.pass }
$controls = @{}; foreach ($row in $TIME.detection_controls) { $controls[$row.name] = $row.went_red_as_expected }
$suitesClean = ($TIME.summary.fail -eq 0) -and ($TIME.summary.detection_failures -eq 0) -and
               ($WORLD.summary.fail -eq 0) -and ($WORLD.summary.detection_failures -eq 0) -and
               ($TXN.summary.fail -eq 0) -and ($TXN.summary.detection_failures -eq 0)
$allPass = $suitesClean -and ($ctestExit -eq 0)
$R.suite = [ordered]@{
  ctest_exit = $ctestExit
  time = [ordered]@{ checks = $TIME.summary.checks; pass = $TIME.summary.pass; fail = $TIME.summary.fail; controls = $TIME.summary.controls; detection_failures = $TIME.summary.detection_failures }
  world = [ordered]@{ checks = $WORLD.summary.checks; fail = $WORLD.summary.fail; detection_failures = $WORLD.summary.detection_failures }
  transactions = [ordered]@{ checks = $TXN.summary.checks; fail = $TXN.summary.fail; detection_failures = $TXN.summary.detection_failures }
  all_pass = $allPass
}

Gate 'CP1_a_piston_assembly_operates_through_time' `
  ($allPass -and $names['P8_1_the_crank_turns_as_time_passes'] -and $names['P8_2_the_motion_is_periodic'] -and $names['P8_5_the_dependent_part_follows_the_driver']) `
  'the crank reads 0, 180 and 360 degrees at 0, 0.25 and 0.5 s, repeats after one second, and the piston lift follows the crank angle through the kernel'

Gate 'CP2_playback_is_deterministic_and_inspection_is_free_of_effect' `
  ($allPass -and $names['P8_3_inspecting_time_does_not_change_the_world'] -and $names['P8_4_playback_is_deterministic_and_order_independent']) `
  'the world content hash is unchanged by twenty inspections, and the same instants sampled in reverse order return identical numbers'

Gate 'CP3_a_building_changes_across_construction_states' `
  ($allPass -and $names['P8_6_a_construction_sequence_can_be_authored_as_one_change'] -and $names['P8_7_the_named_states_are_listed_in_time_order'] -and $names['P8_8_the_building_is_different_at_each_state'] -and $names['P8_9_the_same_part_carries_every_state'] -and $controls['F8_1_an_unknown_state_is_not_invented']) `
  'foundation, frame and finished were authored in one change; the wall reads 0.4, 2.4 and 3.0 m at those states; the same part carries all three; an unknown state returns nothing rather than a guess'

Gate 'CP4_a_body_system_can_be_inspected_across_defined_states' `
  ($allPass -and $names['P8_12_defined_states_can_be_authored_for_a_body_system'] -and $names['P8_13_the_body_reads_differently_at_each_defined_state'] -and $names['P8_14_inspection_across_states_removes_nothing']) `
  'whole body and skeleton only were authored as states; the outer tissue reads visible in one and not in the other; nothing was removed to achieve it'

Gate 'CP5_a_modification_changes_future_behaviour' `
  ($allPass -and $names['P8_15_a_behaviour_parameter_can_be_changed'] -and $names['P8_16_the_future_changed_not_the_present'] -and $names['P8_17_changing_the_future_undoes_exactly'] -and $names['P8_18_motion_can_be_switched_off_without_deleting_it'] -and $controls['F8_3_changing_a_behaviour_that_does_not_exist_is_refused']) `
  'doubling the rotation rate doubled the angle at a future instant while the present instant was unchanged; the change undoes exactly; motion can be disabled without deleting it; a behaviour that does not exist is refused'

Gate 'CP6_time_is_world_content_recorded_and_reversible' `
  ($allPass -and $names['P8_10_authoring_time_undoes_completely'] -and $names['P8_11_and_redoes_completely'] -and $controls['F8_2_a_duration_that_would_cut_off_placed_content_is_refused'] -and $names['P8_25_an_operational_sequence_can_be_authored'] -and $names['P8_26_only_events_up_to_the_inspected_time_are_reported'] -and $names['P8_27_event_detail_is_preserved'] -and $controls['F8_7_an_event_on_a_thing_that_does_not_exist_is_refused'] -and $controls['F8_8_an_event_with_no_type_is_refused']) `
  'keyframes, named states, events and duration go through the transaction path: undone and redone completely, refused when they would cut off placed content, reference a thing that does not exist, or carry no type'

Gate 'CP7_constraints_are_solved_not_only_checked' `
  ($allPass -and $names['P8_19_a_value_beyond_a_limit_is_brought_to_the_limit'] -and $names['P8_20_the_adjustment_is_explained_and_names_the_limit'] -and $names['P8_21_solving_never_touched_the_world'] -and $controls['F8_4_a_value_inside_the_limits_is_left_alone'] -and $controls['F8_5_an_indirect_violation_is_reported_not_approximated']) `
  'a value past its limit is brought to the limit and the adjustment names the limit and the original request; a value inside the limits is untouched; a violation the change never named is reported, not approximated; the world is not touched by solving'

Gate 'CP8_optional_simulation_adapters_can_only_propose' `
  ($allPass -and $names['P8_22_an_adapter_returns_a_change_set_it_cannot_apply_itself'] -and $names['P8_23_the_adapters_proposal_goes_through_the_normal_path'] -and $names['P8_24_an_adapters_change_is_undoable_like_any_other'] -and $controls['F8_6_the_world_still_moves_with_no_adapter_present']) `
  'an adapter is handed a read-only world and returns a change set; the change goes through the transaction path and is undoable; with no adapter at all the world still moves'

Gate 'CP9_the_layers_beneath_still_hold' `
  ($allPass -and ($WORLD.summary.fail -eq 0) -and ($TXN.summary.fail -eq 0)) `
  ("world suite " + $WORLD.summary.checks + " checks and transaction suite " + $TXN.summary.checks + " checks still pass, including save and load compatibility, after new operations were added")

$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools\validation\check-dependencies.ps1') -Root $Root
Gate 'CP10_dependency_direction_still_one_way' ($LASTEXITCODE -eq 0) (($dep | Select-Object -First 1) -as [string])

$R.verdict = if ($R.failures.Count -eq 0) { 'PHASE 8 PASS' } else { 'PHASE 8 FAIL' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
