# Phase 10 automated verification gate: premium product experience.
# The roadmap's list for this phase: a minimal interface, smooth camera and transitions, search, explode to
# inventory, timeline scrubbing, part inspection, conversational edit history, progressive creation indicators,
# simple mode by default, and advanced technical descent only when requested.
#
# Everything except the interface itself and the camera lives in the core, so most of it is decided from the core
# suite. The camera easing, the view-only explode and the honesty of the instruction box are decided from the
# in-engine suite. One thing a machine cannot decide is whether the interface is beautiful; that is the owner's.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d', [string]$UE = 'E:\dekstop application\software\UE_5.8')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$build = Join-Path $Root 'builds\windows-x64\release'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $Root "docs\results\PHASE10-VERIFICATION-$stamp.json"
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); checkpoints = [ordered]@{}; failures = @(); holds = @() }
function Gate([string]$name, [bool]$ok, [string]$evidence) {
  $R.checkpoints[$name] = [ordered]@{ pass = $ok; evidence = $evidence }
  if (-not $ok) { $R.failures += $name }
  "$(if ($ok) {'PASS'} else {'FAIL'}) $name"
}
function Hold([string]$name, [string]$needs) {
  $R.checkpoints[$name] = [ordered]@{ pass = $false; hold = $true; owner_input_required = $needs }
  $R.holds += $name
  "HOLD $name -> $needs"
}

Push-Location $build
$null = & ctest --output-on-failure 2>&1
$ctestExit = $LASTEXITCODE
Pop-Location
$XP = Get-Content -LiteralPath (Join-Path $build 'results\unit-experience.json') -Raw | ConvertFrom-Json
$names = @{}; foreach ($row in $XP.checks) { $names[$row.name] = $row.pass }
$controls = @{}; foreach ($row in $XP.detection_controls) { $controls[$row.name] = $row.went_red_as_expected }
$coreClean = ($XP.summary.fail -eq 0) -and ($XP.summary.detection_failures -eq 0) -and ($ctestExit -eq 0)

# the in-engine suite, run headless
$proj = Join-Path $Root 'apps\studio\NexaStudio.uproject'
$ueOut = Join-Path $Root 'builds\ue'
${env:UE-LocalDataCachePath} = "$ueOut\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$ueOut\tmp"; $env:TEMP = "$ueOut\tmp"; $env:UBT_WORKING_DIR = "$ueOut\UBT"
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$proj" -ExecCmds="Automation RunTests NexaStudio; Quit" `
    -unattended -nosplash -nullrhi -nop4 -ReportExportPath="$ueOut\automation" -abslog="$ueOut\logs\phase10-gate-$stamp.log" | Out-Null
$engine = @{}
$engineClean = $false
$indexPath = Join-Path $ueOut 'automation\index.json'
if (Test-Path $indexPath) {
  $IDX = Get-Content -LiteralPath $indexPath -Raw | ConvertFrom-Json
  foreach ($t in $IDX.tests) { $engine[[string]$t.fullTestPath] = ($t.state -eq 'Success') }
  $engineClean = ($IDX.failed -eq 0) -and ($IDX.succeeded -ge 14)
  $R.engine_suite = [ordered]@{ succeeded = $IDX.succeeded; failed = $IDX.failed }
}
$allPass = $coreClean -and $engineClean
$R.suite = [ordered]@{ ctest_exit = $ctestExit; experience = [ordered]@{ checks = $XP.summary.checks; pass = $XP.summary.pass; fail = $XP.summary.fail; controls = $XP.summary.controls; detection_failures = $XP.summary.detection_failures }; engine_clean = $engineClean; all_pass = $allPass }

Gate 'CP1_search_finds_the_right_part_and_invents_nothing' `
  ($allPass -and $names['P10_1_search_puts_the_exact_name_first'] -and $names['P10_2_search_finds_every_part_that_matches'] -and $names['P10_3_search_finds_things_by_what_they_are'] -and $names['P10_4_search_ignores_case_and_spacing'] -and $controls['F10_1_search_invents_nothing'] -and $engine['NexaStudio.Experience.P10_1_SearchAndInventoryComeFromTheCore']) `
  'exact names rank first, partial and kind matches follow, case and spacing are ignored, a query matching nothing returns nothing, and the app asks the core rather than searching for itself'

Gate 'CP2_explode_to_inventory_is_a_view_and_groups_the_parts' `
  ($allPass -and $names['P10_6_inventory_groups_parts_by_what_they_are'] -and $names['P10_8_every_part_gets_an_explode_offset'] -and $names['P10_10_parts_move_away_from_what_holds_them'] -and $names['P10_11_parts_sitting_on_their_parents_origin_are_fanned_out_not_overlapped'] -and $names['P10_12_exploding_is_a_view_and_changes_nothing'] -and $controls['F10_2_no_explosion_means_no_offsets'] -and $engine['NexaStudio.Experience.P10_3_ExplodeMovesActorsNotTheWorld']) `
  'the inventory accounts for every part grouped by kind; exploding moves the actors on screen, leaves the world content hash untouched, and collapsing puts them back'

Gate 'CP3_part_inspection_is_simple_by_default' `
  ($allPass -and $names['P10_13_inspection_answers_in_ordinary_words'] -and $names['P10_14_inspection_says_what_moves_over_time'] -and $names['P10_15_inspection_says_what_it_is_connected_to'] -and $names['P10_16_simple_mode_shows_nothing_technical'] -and $controls['F10_3_inspecting_something_that_is_not_there_finds_nothing'] -and $engine['NexaStudio.Experience.P10_2_InspectionIsSimpleUntilAsked']) `
  'the plain answer names the part, its material, what holds it, what moves and what it is joined to, and contains no identifier, path or type'

Gate 'CP4_advanced_technical_descent_only_when_requested' `
  ($allPass -and $names['P10_17_advanced_descent_is_available_when_asked'] -and $names['P10_18_advanced_descent_still_starts_with_the_plain_answer']) `
  'asking for technical detail adds identifiers, component properties, behaviour parameters, limits and dependency rules, and still opens with the plain answer'

Gate 'CP5_timeline_scrubbing_is_reversible_and_harmless' `
  ($allPass -and $names['P10_19_scrubbing_the_timeline_shows_different_states'] -and $names['P10_20_scrubbing_back_returns_the_same_state'] -and $names['P10_21_scrubbing_never_changes_the_world']) `
  'two instants read differently, returning to an instant reads identically, and the world content hash is unchanged throughout'

Gate 'CP6_conversational_edit_history' `
  ($allPass -and $names['P10_22_every_instruction_is_remembered_in_order'] -and $names['P10_23_history_records_what_the_system_said_it_would_do'] -and $names['P10_24_history_separates_world_changes_from_view_changes'] -and $names['P10_25_undo_moves_the_history_cursor_and_marks_the_instruction'] -and $names['P10_26_the_shown_history_marks_undone_instructions'] -and $names['P10_27_redo_moves_the_cursor_back'] -and $names['P10_28_a_new_instruction_after_undoing_discards_what_was_undone'] -and $controls['F10_4_nothing_said_means_nothing_to_undo']) `
  'instructions are kept in order with what the system said it would do, view changes are distinguished from world changes, undo and redo move the cursor and mark entries, and a new instruction after undoing discards what was undone'

Gate 'CP7_progressive_creation_indicators' `
  ($allPass -and $names['P10_29_progress_reads_as_a_sentence_a_person_understands'] -and $names['P10_30_progress_has_a_fraction_for_a_bar'] -and $names['P10_31_finished_progress_says_so'] -and $controls['F10_5_no_work_means_no_false_progress'] -and $engine['NexaStudio.Experience.P10_6_ProgressIsReportedWhileBuilding']) `
  'progress reads as a sentence, carries a fraction for a bar, says when it is finished, shows no false progress when there is no work, and in the app reports building while jobs are pending and finished afterwards'

Gate 'CP8_smooth_camera_and_transitions' `
  ($allPass -and $engine['NexaStudio.Experience.P10_4_CameraMovesSmoothlyAndArrives']) `
  'a camera move eases rather than teleporting, arrives at exactly where it was sent, and smoothing can be switched off for an instant move'

Gate 'CP9_ordinary_words_are_refused_honestly_while_no_model_is_configured' `
  ($allPass -and $engine['NexaStudio.Experience.P10_5_OrdinaryWordsAreRefusedHonestly']) `
  'a sentence in ordinary words is not pretended to be understood: the app says no language model is configured, changes nothing, and still remembers what was asked. A structured instruction is carried out, takes effect, and undoes exactly'

$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools\validation\check-dependencies.ps1') -Root $Root
Gate 'CP10_dependency_direction_still_one_way' ($LASTEXITCODE -eq 0) (($dep | Select-Object -First 1) -as [string])

Hold 'CP11_the_interface_is_good_enough_to_ship' `
  'owner judgement. Whether the interface is minimal, legible and pleasant is not a mechanical question. The controls, wording and layout are in place and proven to work; only a person can say whether it feels like a premium product.'

$R.verdict = if ($R.failures.Count -gt 0) { 'PHASE 10 FAIL' } elseif ($R.holds.Count -gt 0) { 'PHASE 10 CORE PASS - OWNER JUDGEMENT HOLD' } else { 'PHASE 10 PASS' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 8) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
