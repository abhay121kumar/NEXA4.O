# Phase 1A automated verification gate (roadmap: "Phase 1A -> automated verification -> Phase 2").
# Rebuilds and runs the suite, then asserts each Phase 1A checkpoint is covered by named checks that PASS.
# Writes docs/results/PHASE1A-VERIFICATION-<utc>.json. Exit 0 only if every checkpoint holds.
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4'; $N4 = Join-Path $Root 'nexa4d'
$res = Join-Path $N4 'builds\windows-x64\release\results'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $N4 "docs\results\PHASE1A-VERIFICATION-$stamp.json"
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); checkpoints = [ordered]@{}; failures = @() }

$b = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $N4 'tools\build\configure-and-build.ps1') -Preset windows-x64-release
$R.build_and_ctest_exit = $LASTEXITCODE
if ($LASTEXITCODE -ne 0) { $R.failures += 'build or ctest failed' }

function Load($name) { Get-Content -LiteralPath (Join-Path $res $name) -Raw | ConvertFrom-Json }
$F = Load 'unit-foundation.json'; $W = Load 'unit-world.json'; $T = Load 'unit-transactions.json'; $P = Load 'perf-large-world.json'; $M = Load 'compat-migration.json'
function Passed($doc, [string[]]$names) { foreach ($n in $names) { $c = $doc.checks | Where-Object { $_.name -eq $n }; if (-not $c -or -not $c.pass) { return $false } }; return $true }
function Gate([string]$name, [bool]$ok, [string]$evidence) { $R.checkpoints[$name] = [ordered]@{ pass = $ok; evidence = $evidence }; if (-not $ok) { $R.failures += $name }; "$(if ($ok) {'PASS'} else {'FAIL'}) $name" }

Gate 'CP1_four_fixtures_migrate_without_information_loss' (Passed $M @('migrate.stool.json.information_preserved','migrate.room.json.information_preserved','migrate.piston_assembly.json.information_preserved','migrate.skeleton.json.information_preserved','migrate.stool.json.ids_preserved','migrate.room.json.ids_preserved','migrate.piston_assembly.json.ids_preserved','migrate.skeleton.json.ids_preserved')) 'compat-migration.json information_preserved + ids_preserved x4; control migrate.control_dropped_field_detected red'
Gate 'CP2_large_synthetic_world_validates_and_serializes' (Passed $P @('large.entity_count','large.validates_clean','large.serializes','large.round_trip_identical_hash','large.total_time_under_120s')) ("perf-large-world.json 50,000 entities; validate " + $P.timings_ms.validate_ms + " ms; serialize " + $P.timings_ms.serialize_ms + " ms; deserialize " + $P.timings_ms.deserialize_ms + " ms")
Gate 'CP3_unknown_future_component_types_preserved' (Passed $W @('world.unknown_component_preserved_through_round_trip','world.unknown_component_is_info_not_error','world.unknown_component_json_field_preserved') -and (Passed $F @('properties.unknown_json_payload_preserved'))) 'unit-world.json + unit-foundation.json'
Gate 'CP4_undo_redo_across_dependency_driven_edits' (Passed $T @('txn.dependent_changes_reported_with_rule','txn.dependency_propagated_to_world','txn.undo_redo_canonical_exact_across_dependency_edit','txn.transitive_propagation','txn.undo_restores_removed_subtree_exactly')) 'unit-transactions.json; control txn.control_removed_rule_stops_propagation red'
Gate 'CP5_old_saved_worlds_can_be_migrated' (Passed $M @('migrate.handwritten_v1_loads','migrate.unknown_format_rejected','migrate.stool.json.detected_as_v1')) 'compat-migration.json handwritten v1 document + generated v1 fixtures'
$ctrl = @($F.detection_controls + $W.detection_controls + $T.detection_controls + $M.detection_controls)
Gate 'CP6_all_detection_controls_red' (($ctrl | Where-Object { -not $_.went_red_as_expected }).Count -eq 0 -and $ctrl.Count -ge 9) ("$($ctrl.Count) controls, all red")
$totalChecks = $F.summary.checks + $W.summary.checks + $T.summary.checks + $P.summary.checks + $M.summary.checks
$totalFail = $F.summary.fail + $W.summary.fail + $T.summary.fail + $P.summary.fail + $M.summary.fail
$R.totals = [ordered]@{ checks = $totalChecks; fail = $totalFail; controls = $ctrl.Count }
$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $N4 'tools\validation\check-dependencies.ps1') -Root $N4
Gate 'CP7_dependency_direction_clean' ($LASTEXITCODE -eq 0) ($dep | Select-Object -First 1)
$R.measured_limitation = [ordered]@{ local_edit_ms_on_50k_entities = $P.timings_ms.local_edit_ms; undo_ms = $P.timings_ms.undo_ms; note = 'transaction apply copies and canonically serialises the whole world (snapshot undo) - O(world). Correct for 1A; Phase 2 kernel must use incremental dirty regions and command-inverse undo to meet real-time targets.' }
$R.verdict = if ($R.failures.Count -eq 0) { 'PHASE 1A PASS' } else { 'PHASE 1A HOLD' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"totals: checks=$totalChecks fail=$totalFail controls=$($ctrl.Count)"; "VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
