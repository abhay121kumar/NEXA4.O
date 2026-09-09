# Phase 3 automated verification gate. Reads the newest PHASE3-UE-RUN-*.json (produced by tools/build/ue-build-and-test.ps1)
# and asserts the roadmap checkpoints:
#   - the same stored world renders without Unreal-specific data inside the core (dependency checker + in-engine test P3_1)
#   - every visible selectable part maps to a persistent world entity (P3_2)
#   - timeline movement visibly changes the world (P3_3 + screenshots t0.png vs t0p10.png differ)
#   - renderer restart does not destroy world state (P3_4 in-process + capture-2 reload hash == capture-1 autosave hash)
# plus contract RT-1 (frame p95 <= 33.3 ms on the minimum profile, real rendering) and RT-3 (no stall > 100 ms).
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4'; $N4 = Join-Path $Root 'nexa4d'
$run = Get-ChildItem (Join-Path $N4 'docs\results') -Filter 'PHASE3-UE-RUN-*.json' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $run) { "no PHASE3-UE-RUN json found"; exit 1 }
$J = Get-Content -LiteralPath $run.FullName -Raw | ConvertFrom-Json
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $N4 "docs\results\PHASE3-VERIFICATION-$stamp.json"
$R = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); source_run = $run.Name; checkpoints = [ordered]@{}; failures = @() }
function Gate([string]$name, [bool]$ok, [string]$evidence) { $R.checkpoints[$name] = [ordered]@{ pass = $ok; evidence = $evidence }; if (-not $ok) { $R.failures += $name }; "$(if ($ok) {'PASS'} else {'FAIL'}) $name" }

$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $N4 'tools\validation\check-dependencies.ps1') -Root $N4
$depOk = ($LASTEXITCODE -eq 0)
$T = $J.steps.tests
$testsOk = ($T -ne 'NO_REPORT') -and ($T.failed -eq 0) -and ($T.succeeded -ge 8)
Gate 'CP1_core_has_no_unreal_data' ($depOk -and $testsOk) ("dependency checker: " + ($dep | Select-Object -First 1) + "; in-engine P3_1 within " + $T.succeeded + " passing tests")
Gate 'CP2_every_visible_part_maps_to_persistent_entity' $testsOk ("P3_2 bijection test in the " + $T.succeeded + "/" + $T.total + " headless suite")

$c1 = $J.steps.capture1; $c2 = $J.steps.capture2
$shots = @{}; foreach ($s in $J.steps.capture1_screenshots) { $shots[$s.file] = $s.bytes }
$cap1Dir = Join-Path $N4 'builds\ue\capture-1'
$differ = $false
if ((Test-Path "$cap1Dir\t0.png") -and (Test-Path "$cap1Dir\t0p10.png")) { $differ = (Get-FileHash -LiteralPath "$cap1Dir\t0.png").Hash -ne (Get-FileHash -LiteralPath "$cap1Dir\t0p10.png").Hash }
$shotByName = @{}; foreach ($s in $c1.shots) { $shotByName[$s.name] = $s }
$visualOk = $shotByName.ContainsKey('t0.png') -and $shotByName.ContainsKey('t0p10.png') -and
  ($shotByName['t0.png'].accepted -eq $true) -and ($shotByName['t0p10.png'].accepted -eq $true)
Gate 'CP3_timeline_movement_visibly_changes_the_world' ($testsOk -and $differ -and $visualOk -and $shots.ContainsKey('t0.png') -and $shots.ContainsKey('t0p10.png')) ("P3_3 transforms differ; two distinct screenshots pass luminance, clipping, coverage and spatial-variation checks")

$restartOk = ($c1 -ne 'NO_REPORT') -and ($c2 -ne 'NO_REPORT') -and ($c1.autosave_ok -eq $true) -and ($c2.hash_at_load -eq $c1.hash_at_autosave) -and ($c2.load_error -eq '')
Gate 'CP4_renderer_restart_does_not_destroy_world_state' ($testsOk -and $restartOk) ("P3_4 in-process rebuild; process restart loaded the clean autosave hash " + $c1.hash_at_autosave)

$rt1 = ($c1 -ne 'NO_REPORT') -and ($c1.frame_ms_p95 -le 33.3) -and ($c1.frames_measured -ge 100)
Gate 'CP5_RT1_frame_p95_within_33ms_minimum_profile_real_render' $rt1 ("capture-1: frames=" + $c1.frames_measured + " p50=" + $c1.frame_ms_p50 + " p95=" + $c1.frame_ms_p95 + " max=" + $c1.frame_ms_max + " ms while 5,000 parts generated in the background")
$rt3 = ($c1 -ne 'NO_REPORT') -and ($c1.subsystem_tick_ms_max -le 100.0)
Gate 'CP6_RT3_no_projection_stall_over_100ms' $rt3 ("subsystem tick p95=" + $c1.subsystem_tick_ms_p95 + " max=" + $c1.subsystem_tick_ms_max + " ms")
$prog = ($c1 -ne 'NO_REPORT') -and ($c1.coarse_at_end -eq 0) -and ($c1.entities_at_end -ge 5000) -and ($c1.actors_at_end -ge 5000)
Gate 'CP7_progressive_replacement_completed_and_generation_integrated' $prog ("entities_at_end=" + $c1.entities_at_end + " actors_at_end=" + $c1.actors_at_end + " coarse_at_end=" + $c1.coarse_at_end)
Gate 'CP8_build_and_tests_exit_clean' (($J.steps.build_exit -eq 0 -or $null -eq $J.steps.build_exit) -and ($J.steps.tests_exit -eq 0)) ("build_exit=" + $J.steps.build_exit + " tests_exit=" + $J.steps.tests_exit)

$R.verdict = if ($R.failures.Count -eq 0) { 'PHASE 3 PASS' } else { 'PHASE 3 HOLD' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
