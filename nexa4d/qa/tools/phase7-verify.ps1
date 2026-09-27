# Phase 7 automated verification gate: real-time conversational modification.
# Roadmap checkpoints:
#   - correct target selected
#   - unaffected content remains semantically unchanged
#   - dependent changes are visible
#   - undo/redo is reliable
#   - the user can continue speaking while refinement runs
# Phase 7 changed the runtime kernel (finished job results could be dropped), so the runtime suite is gated here too.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$build = Join-Path $Root 'builds\windows-x64\release'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $Root "docs\results\PHASE7-VERIFICATION-$stamp.json"
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); checkpoints = [ordered]@{}; failures = @() }
function Gate([string]$name, [bool]$ok, [string]$evidence) {
  $R.checkpoints[$name] = [ordered]@{ pass = $ok; evidence = $evidence }
  if (-not $ok) { $R.failures += $name }
  "$(if ($ok) {'PASS'} else {'FAIL'}) $name"
}

Push-Location $build
$null = & ctest --output-on-failure 2>&1
$ctestExit = $LASTEXITCODE
Pop-Location
$IX = Get-Content -LiteralPath (Join-Path $build 'results\unit-interaction.json') -Raw | ConvertFrom-Json
$RT = Get-Content -LiteralPath (Join-Path $build 'results\unit-runtime.json') -Raw | ConvertFrom-Json
$names = @{}; foreach ($row in $IX.checks) { $names[$row.name] = $row.pass }
$controls = @{}; foreach ($row in $IX.detection_controls) { $controls[$row.name] = $row.went_red_as_expected }
$rtChecks = @{}; foreach ($row in $RT.checks) { $rtChecks[$row.name] = $row.pass }
$allPass = ($IX.summary.fail -eq 0) -and ($IX.summary.detection_failures -eq 0) -and ($RT.summary.fail -eq 0) -and ($RT.summary.detection_failures -eq 0) -and ($ctestExit -eq 0)
$R.suite = [ordered]@{
  ctest_exit = $ctestExit
  interaction = [ordered]@{ checks = $IX.summary.checks; pass = $IX.summary.pass; fail = $IX.summary.fail; controls = $IX.summary.controls; detection_failures = $IX.summary.detection_failures }
  runtime = [ordered]@{ checks = $RT.summary.checks; pass = $RT.summary.pass; fail = $RT.summary.fail; detection_failures = $RT.summary.detection_failures }
  all_pass = $allPass
}

Gate 'CP1_the_correct_target_is_selected' `
  ($allPass -and $names['P7_1_an_ordinary_phrase_finds_the_right_part'] -and $names['P7_2_case_and_spacing_do_not_matter'] -and $names['P7_3_a_phrase_matches_a_name_written_with_an_underscore'] -and $controls['F7_1_two_things_of_the_same_kind_are_reported_as_ambiguous'] -and $controls['F7_2_a_phrase_that_matches_nothing_is_reported']) `
  'an ordinary phrase reaches the right part regardless of articles, case, spacing or underscores; an ambiguous phrase is reported with its candidates instead of guessed; a phrase matching nothing is reported'

Gate 'CP2_a_change_is_proposed_before_it_is_made' `
  ($allPass -and $names['P7_4_a_proposal_is_produced_for_a_plain_instruction'] -and $names['P7_5_proposing_does_not_change_the_world'] -and $names['P7_9_dependency_analysis_left_the_world_alone'] -and $names['P7_6_the_proposal_is_explained_in_ordinary_words'] -and $controls['F7_3_a_value_that_does_not_exist_is_refused'] -and $controls['F7_4_an_incomplete_instruction_is_refused']) `
  'the world content hash is unchanged by proposing and by dependency analysis; the proposal is explained in ordinary words; an instruction naming a value that does not exist, or missing a required part, is refused'

Gate 'CP3_dependent_changes_are_visible' `
  ($allPass -and $names['P7_7_dependent_changes_are_visible_before_the_change_is_made'] -and $names['P7_8_the_dependent_effects_are_explained'] -and $names['P7_11_the_dependent_parts_actually_moved'] -and $names['P7_12_what_the_proposal_predicted_is_what_happened']) `
  'the two dependent values were named with their new numbers before the change was applied, and the count applied matched the count predicted'

Gate 'CP4_unaffected_content_is_semantically_unchanged' `
  ($allPass -and $names['P7_13_unaffected_content_is_semantically_unchanged'] -and $names['P7_22_only_the_subtree_went'] -and $names['P7_24_isolating_is_a_view_instruction_not_a_world_change']) `
  'values and positions outside the change are bit-identical afterwards; removing a part took its subtree and nothing else; isolating changed what is shown without touching the world'

Gate 'CP5_undo_and_redo_are_reliable' `
  ($allPass -and $names['P7_14_undo_restores_the_world_exactly'] -and $names['P7_15_redo_reapplies_it_exactly'] -and $names['P7_16_undo_after_redo_is_still_exact'] -and $names['P7_23_removal_undoes_completely'] -and $names['P7_29_undo_and_redo_are_exact_after_all_of_it']) `
  'undo returns the world to the exact content hash it had, redo reapplies exactly, a removal undoes completely, and both stay exact after mixed spoken and generated work'

Gate 'CP6_the_person_can_keep_speaking_while_refinement_runs' `
  ($allPass -and $names['P7_25_instructions_are_accepted_while_work_is_pending'] -and $names['P7_26_every_instruction_was_applied_in_order'] -and $names['P7_27_the_instructions_took_effect'] -and $names['P7_28_the_background_refinement_still_finished']) `
  'three instructions were accepted while eight refinement jobs were pending, applied in the order spoken, all took effect, and the refinement still finished with every generated part present'

Gate 'CP7_moving_one_thing_relative_to_another_works_by_name' `
  ($allPass -and $names['P7_17_a_move_resolves_both_the_thing_and_the_reference'] -and $names['P7_18_the_move_applies'] -and $names['P7_19_the_thing_is_beside_the_reference'] -and $controls['F7_5_moving_a_thing_beside_itself_is_refused']) `
  'a move resolved both the thing and the reference by name and placed it at the requested offset; moving a thing beside itself is refused'

Gate 'CP8_the_dropped_job_defect_is_covered_in_the_runtime_suite' `
  ($allPass -and $rtChecks['kernel.tick_until_idle_integrates_every_job'] -and $rtChecks['kernel.no_work_is_pending_once_everything_is_integrated']) `
  'ticking until no work is pending now integrates all eight jobs (161 entities); pending work reads zero only once everything is integrated'

$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools\validation\check-dependencies.ps1') -Root $Root
Gate 'CP9_dependency_direction_still_one_way' ($LASTEXITCODE -eq 0) (($dep | Select-Object -First 1) -as [string])

$R.verdict = if ($R.failures.Count -eq 0) { 'PHASE 7 PASS' } else { 'PHASE 7 FAIL' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
