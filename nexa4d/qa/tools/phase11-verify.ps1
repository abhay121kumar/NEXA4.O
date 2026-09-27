# Phase 11 automated verification gate: production hardening.
# Roadmap checkpoints:
#   - release builds contain no development artifacts
#   - generated files stay under builds/
#   - old world versions migrate
#   - provider outages do not corrupt projects
#   - clean installation and upgrade paths are tested
# Two items on the phase's list cannot be closed by machine: an installer and updater, and signed release artifacts.
# Both need a signing certificate and a distribution channel, which only the owner can supply, so they are holds.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$build = Join-Path $Root 'builds\windows-x64\release'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $Root "docs\results\PHASE11-VERIFICATION-$stamp.json"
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
function Newest([string]$pattern) {
  return Get-ChildItem (Join-Path $Root 'docs\results') -Filter $pattern -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
}

Push-Location $build
$null = & ctest --output-on-failure 2>&1
$ctestExit = $LASTEXITCODE
Pop-Location
$SES = Get-Content -LiteralPath (Join-Path $build 'results\unit-session.json') -Raw | ConvertFrom-Json
$MIG = Get-Content -LiteralPath (Join-Path $build 'results\compat-migration.json') -Raw -ErrorAction SilentlyContinue | ConvertFrom-Json
$names = @{}; foreach ($row in $SES.checks) { $names[$row.name] = $row.pass }
$controls = @{}; foreach ($row in $SES.detection_controls) { $controls[$row.name] = $row.went_red_as_expected }
$coreClean = ($SES.summary.fail -eq 0) -and ($SES.summary.detection_failures -eq 0) -and ($ctestExit -eq 0)
$R.suite = [ordered]@{ ctest_exit = $ctestExit; session = [ordered]@{ checks = $SES.summary.checks; pass = $SES.summary.pass; fail = $SES.summary.fail; controls = $SES.summary.controls; detection_failures = $SES.summary.detection_failures }; core_clean = $coreClean }

Gate 'CP1_autosave_is_atomic_kept_and_on_a_policy' `
  ($coreClean -and $names['P11_2_autosaves_are_written'] -and $names['P11_3_only_the_agreed_number_of_autosaves_is_kept'] -and $names['P11_4_no_half_written_file_is_left_behind'] -and $names['P11_5_the_first_autosave_happens_at_once'] -and $names['P11_6_but_an_autosave_can_be_forced_when_it_matters'] -and $controls['F11_1_autosaves_do_not_run_more_often_than_agreed']) `
  'autosaves are written through a temporary file and a rename, pruned to the agreed count, never left half written, immediate on the first call, forceable when it matters, and refused when the interval has not elapsed'

Gate 'CP2_a_killed_session_is_recovered_and_a_clean_one_is_not' `
  ($coreClean -and $names['P11_7_a_killed_session_is_detected'] -and $names['P11_8_the_offer_is_made_in_ordinary_words'] -and $names['P11_9_the_work_comes_back_exactly'] -and $controls['F11_2_a_properly_closed_session_is_not_offered_back'] -and $controls['F11_3_a_directory_with_no_session_offers_nothing'] -and $controls['F11_4_a_missing_autosave_is_reported_not_pretended']) `
  'a session that never closed is detected from its marker and its work comes back to the same content hash; a properly closed session, an unused directory and a missing autosave each report the truth instead of offering something'

Gate 'CP3_provider_outages_do_not_corrupt_projects' `
  ($coreClean -and $controls['F11_5_a_provider_outage_is_reported_with_its_cause'] -and $names['P11_10_nothing_already_built_is_damaged_by_an_outage'] -and $names['P11_11_where_it_got_to_can_be_written_down'] -and $names['P11_12_building_resumes_and_finishes_after_the_provider_returns'] -and $names['P11_13_the_project_is_still_openable_afterwards']) `
  'a provider going down mid-build left the content hash unchanged and the world valid, the position was written down, building resumed and finished when the provider returned, and the project needed no recovery afterwards'

$migrationOk = $false
$migrationEvidence = 'compat-migration.json not found'
if ($MIG) {
  $migrationOk = ($MIG.summary.fail -eq 0) -and ($MIG.summary.detection_failures -eq 0) -and ($MIG.summary.checks -ge 1)
  $migrationEvidence = "the compatibility suite ran " + $MIG.summary.checks + " checks with " + $MIG.summary.fail + " failures and " + $MIG.summary.controls + " detection controls, over stored v1 fixtures loaded and migrated forward"
}
Gate 'CP4_old_world_versions_migrate' ($coreClean -and $migrationOk) $migrationEvidence

$staging = Newest 'PHASE11-RELEASE-STAGING-*.json'
$stagingOk = $false; $stagingEvidence = 'no release staging record found'
if ($staging) {
  $ST = Get-Content -LiteralPath $staging.FullName -Raw | ConvertFrom-Json
  $stagingOk = (@($ST.problems).Count -eq 0) -and ($ST.summary.development_artifacts -eq 0) -and ($ST.staged_files -gt 0)
  $stagingEvidence = "staged " + $ST.staged_files + " files with " + $ST.summary.development_artifacts + " development artifacts, checked against a list of object files, build systems, test sources, logs, part files and autosaves"
}
Gate 'CP5_release_builds_contain_no_development_artifacts' $stagingOk $stagingEvidence

$generatedOk = $false; $generatedEvidence = 'no release staging record found'
if ($staging) {
  $ST = Get-Content -LiteralPath $staging.FullName -Raw | ConvertFrom-Json
  $generatedOk = ($ST.summary.generated_outside_builds -eq 0)
  $generatedEvidence = "no generated directory outside builds/, with one named exception: " + $ST.generated_exception
}
Gate 'CP6_generated_files_stay_under_builds' $generatedOk $generatedEvidence

$installOk = $false; $installEvidence = 'no release staging record found'
if ($staging) {
  $ST = Get-Content -LiteralPath $staging.FullName -Raw | ConvertFrom-Json
  $installOk = ($ST.clean_install_rehearsal.opened -eq $true)
  $installEvidence = "a fresh directory was given only the staged material and opened " + [string]$ST.clean_install_rehearsal.world + ": " + [string]$ST.clean_install_rehearsal.detail
}
Gate 'CP7_a_clean_installation_opens_and_upgrades_an_old_world' $installOk $installEvidence

$inventory = Newest 'DEPENDENCY-LICENCE-INVENTORY-*.json'
$inventoryOk = $false; $inventoryEvidence = 'no dependency inventory found'
if ($inventory) {
  $IV = Get-Content -LiteralPath $inventory.FullName -Raw | ConvertFrom-Json
  $inventoryOk = ($IV.summary.missing_licences -eq 0) -and (@($IV.problems).Count -eq 0) -and ($IV.summary.components -ge 1)
  $inventoryEvidence = "" + $IV.summary.components + " components inventoried, " + $IV.summary.vendored + " of them vendored source, " + $IV.summary.missing_licences + " missing licences"
}
Gate 'CP8_every_dependency_is_inventoried_with_its_licence' $inventoryOk $inventoryEvidence

$matrix = Newest 'COMPATIBILITY-MATRIX-*.json'
$matrixOk = $false; $matrixEvidence = 'no compatibility matrix found'
if ($matrix) {
  $MX = Get-Content -LiteralPath $matrix.FullName -Raw | ConvertFrom-Json
  $config = @($MX.configurations)[0]
  $gateCount = @($config.gates.PSObject.Properties).Count
  $matrixOk = ($gateCount -ge 10) -and (@($MX.untested).Count -ge 1)
  $matrixEvidence = "one measured configuration carrying " + $gateCount + " phase verdicts, with " + @($MX.untested).Count + " untested configurations named rather than implied"
}
Gate 'CP9_the_compatibility_matrix_is_measured_and_names_what_is_untested' $matrixOk $matrixEvidence

$soak = Newest 'PHASE11-SOAK-*.json'
$soakOk = $false; $soakEvidence = 'no soak record found'
if ($soak) {
  $SK = Get-Content -LiteralPath $soak.FullName -Raw | ConvertFrom-Json
  $settled = @($SK.samples | Where-Object { $_.at_s -ge 60 } | ForEach-Object { [double]$_.working_set_mb })
  $growthAfterWarmup = if ($settled.Count -ge 2) { ($settled[-1] - $settled[0]) } else { 999 }
  $soakOk = ($SK.ran_seconds -ge 240) -and ($SK.world_returned_to_itself_every_cycle -eq $true) -and
            ($SK.save_and_reload_matched_every_time -eq $true) -and ($SK.world_always_internally_consistent -eq $true) -and
            ($growthAfterWarmup -le 5.0)
  $soakEvidence = "ran " + [math]::Round($SK.ran_seconds, 0) + " s over " + $SK.cycles + " cycles with " + $SK.undos +
                  " undos and " + $SK.reloads + " reloads: the world returned to its starting content hash every cycle, every save reloaded identically, it stayed internally consistent, and the working set moved " +
                  [math]::Round($growthAfterWarmup, 1) + " MB after the first minute (peak " + $SK.working_set_peak_mb + " MB, worst tick " + $SK.worst_tick_ms + " ms)"
  $R.soak = [ordered]@{ ran_seconds = $SK.ran_seconds; cycles = $SK.cycles; growth_after_warmup_mb = $growthAfterWarmup; peak_mb = $SK.working_set_peak_mb; worst_tick_ms = $SK.worst_tick_ms }
}
Gate 'CP10_a_long_session_does_not_drift_or_leak' $soakOk $soakEvidence

Gate 'CP11_telemetry_is_off_until_it_is_turned_on_and_says_what_it_records' `
  ($coreClean -and $controls['F11_6_nothing_is_recorded_while_telemetry_is_off'] -and $controls['F11_7_and_nothing_is_written_while_it_is_off'] -and $names['P11_14_once_turned_on_it_counts_and_measures'] -and $names['P11_15_it_says_exactly_what_it_records'] -and $names['P11_17_what_is_written_carries_no_content_and_no_identity'] -and $controls['F11_8_turning_it_off_forgets_what_it_had']) `
  'nothing is counted or written while telemetry is off; once on it records counts and timings only, names exactly what it records, is written locally, carries no content or identity, and forgets what it had when switched off'

Gate 'CP12_a_minimum_installation_still_works_and_says_what_is_missing' `
  ($coreClean -and $names['P11_19_with_nothing_configured_the_product_still_works'] -and $names['P11_20_it_says_what_still_works'] -and $names['P11_21_and_says_plainly_what_does_not_and_why'] -and $names['P11_22_a_full_installation_reports_everything_available'] -and $controls['F11_9_with_nowhere_to_write_it_says_so_rather_than_pretending']) `
  'with no model, no providers and no renderer a person can still open, inspect, change and move through a world, and each missing capability is named with the reason'

$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools\validation\check-dependencies.ps1') -Root $Root
Gate 'CP13_dependency_direction_still_one_way' ($LASTEXITCODE -eq 0) (($dep | Select-Object -First 1) -as [string])

Hold 'CP14_installer_updater_and_signed_artifacts' `
  'a code signing certificate and a distribution channel. Nothing here is signed, no installer is built, and no update endpoint exists. The staged release layout and its manifest with per-file SHA-256 hashes are in place so that signing and packaging have something to act on.'

$R.verdict = if ($R.failures.Count -gt 0) { 'PHASE 11 FAIL' } elseif ($R.holds.Count -gt 0) { 'PHASE 11 CORE PASS - SIGNING AND PACKAGING HOLD' } else { 'PHASE 11 PASS' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 8) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
