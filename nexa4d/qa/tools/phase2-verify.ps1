# Phase 2 automated verification gate. Rebuilds + runs the suite, captures the hardware profile the numbers were
# measured on, and asserts each Phase 2 checkpoint against named checks. Writes docs/results/PHASE2-VERIFICATION-<utc>.json.
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4'; $N4 = Join-Path $Root 'nexa4d'
$res = Join-Path $N4 'builds\windows-x64\release\results'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $N4 "docs\results\PHASE2-VERIFICATION-$stamp.json"
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); checkpoints = [ordered]@{}; failures = @() }

# fixed hardware profile: measured here, compared with the contract's "minimum" profile
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1; $ram = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory/1GB,1)
$contract = Get-Content -LiteralPath (Join-Path $N4 'docs\specifications\NEXA-4D-CREATION-CONTRACT-v0.3.json') -Raw | ConvertFrom-Json
$R.hardware_profile = [ordered]@{ measured_cpu = $cpu.Name.Trim(); measured_ram_gb = $ram; contract_minimum_cpu = $contract.hardware_profiles.minimum.cpu; matches_contract_minimum = ($contract.hardware_profiles.minimum.cpu -like "*$($cpu.Name.Trim().Split(' ')[-1])*") }

$b = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $N4 'tools\build\configure-and-build.ps1') -Preset windows-x64-release
$R.build_and_ctest_exit = $LASTEXITCODE
if ($LASTEXITCODE -ne 0) { $R.failures += 'build or ctest failed' }
$warnings = @($b | Where-Object { $_ -match 'warning:' }).Count
$R.compiler_warnings = $warnings

function Load($name) { Get-Content -LiteralPath (Join-Path $res $name) -Raw | ConvertFrom-Json }
$K = Load 'unit-runtime.json'; $P = Load 'perf-kernel.json'; $T = Load 'unit-transactions.json'; $W = Load 'unit-world.json'; $L = Load 'perf-large-world.json'
function Passed($doc, [string[]]$names) { foreach ($n in $names) { $c = $doc.checks | Where-Object { $_.name -eq $n }; if (-not $c -or -not $c.pass) { return $false } }; return $true }
function Gate([string]$name, [bool]$ok, [string]$evidence) { $R.checkpoints[$name] = [ordered]@{ pass = $ok; evidence = $evidence }; if (-not $ok) { $R.failures += $name }; "$(if ($ok) {'PASS'} else {'FAIL'}) $name" }

Gate 'CP1_runtime_responsive_during_background_generation' (Passed $K @('kernel.RT3_no_main_thread_stall_over_100ms_during_generation','kernel.tick_p95_within_interactive_frame_budget_33ms','kernel.all_background_chunks_integrated','kernel.ticks_sampled','kernel.background_job_integrated')) ("tick p95 " + $K.timings_ms.k6_tick_p95_ms + " ms, max " + $K.timings_ms.k6_tick_max_ms + " ms while 5,000 parts generated in background; control stall detector red")
Gate 'CP2_thousands_of_entities_update_incrementally' (Passed $K @('kernel.thousands_of_entities_update_incrementally','kernel.delta_since_generation_is_incremental','kernel.undo_redo_emit_deltas_and_restore')) 'mirror built only from deltas equals authoritative state over 5,000 entities; control: consumer ignoring deltas is stale'
Gate 'CP3_consumers_cannot_corrupt_authoritative_state' (Passed $K @('kernel.snapshot_immutable_under_concurrent_writes','kernel.only_write_path_is_submit') -and (Passed $T @('txn.rejected_change_leaves_world_untouched','txn.atomic_rejection_on_bad_op'))) 'const view + immutable snapshots; concurrent reader saw 0 hash changes across 100 writes; write path only via validated change sets'
Gate 'CP4_performance_measured_on_fixed_hardware_profile' ($R.hardware_profile.matches_contract_minimum -and (Passed $P @('perf.local_edit_under_50ms_on_50k','perf.undo_under_50ms_on_50k','perf.redo_under_50ms_on_50k','perf.add_100_entities_under_50ms','perf.remove_and_undo_subtree_under_250ms','perf.world_intact_after_undo'))) ("profile: " + $R.hardware_profile.measured_cpu + "; local edit " + $P.timings_ms.local_edit_ms + " ms; undo " + $P.timings_ms.undo_ms + " ms; add-100 " + $P.timings_ms.add_100_entities_ms + " ms; remove-500 " + $P.timings_ms.remove_500_subtree_ms + " ms; snapshot-50k " + $P.timings_ms.snapshot_50k_ms + " ms")
Gate 'CP5_components_present' (Passed $K @('kernel.generation_increments','clock.seek_and_dynamic_state','clock.play_rate_advance','clock.clamps_to_duration','kernel.events_dispatched_on_tick_thread','kernel.save_load_round_trip_identical','kernel.save_is_atomic_no_temp_left','kernel.load_requires_full_resync','streaming.asset_loaded_via_changeset','streaming.missing_asset_structured_failure')) 'world storage, dirty regions, job scheduler, timeline clock, event dispatcher, background jobs, asset streaming, snapshot publication, transaction application, save/load'
Gate 'CP6_phase1a_suites_still_pass_on_new_transaction_log' (($T.summary.fail -eq 0) -and ($W.summary.fail -eq 0) -and ($L.summary.fail -eq 0)) ("transactions " + $T.summary.pass + "/" + $T.summary.checks + ", world " + $W.summary.pass + "/" + $W.summary.checks + ", large-world " + $L.summary.pass + "/" + $L.summary.checks)
$ctrl = @($K.detection_controls)
Gate 'CP7_detection_controls_red' (($ctrl | Where-Object { -not $_.went_red_as_expected }).Count -eq 0 -and $ctrl.Count -ge 3) ("$($ctrl.Count) controls red")
Gate 'CP8_no_compiler_warnings' ($warnings -eq 0) ("warnings=$warnings")
$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $N4 'tools\validation\check-dependencies.ps1') -Root $N4
Gate 'CP9_dependency_direction_clean' ($LASTEXITCODE -eq 0) ($dep | Select-Object -First 1)
$R.limitation_1a_resolved = [ordered]@{ phase1a_local_edit_ms = $L.timings_ms.local_edit_ms; phase2_local_edit_ms = $P.timings_ms.local_edit_ms; phase1a_undo_ms = $L.timings_ms.undo_ms; phase2_undo_ms = $P.timings_ms.undo_ms; note = 'perf_large_world still uses the 1A-style measurement through the same TransactionLog; both suites now run the O(touched) log' }
$R.totals = [ordered]@{ runtime_checks = $K.summary.checks; runtime_fail = $K.summary.fail; perf_checks = $P.summary.checks; perf_fail = $P.summary.fail }
$R.verdict = if ($R.failures.Count -eq 0) { 'PHASE 2 PASS' } else { 'PHASE 2 HOLD' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"hardware: $($R.hardware_profile.measured_cpu) | contract-minimum match=$($R.hardware_profile.matches_contract_minimum)"; "VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
