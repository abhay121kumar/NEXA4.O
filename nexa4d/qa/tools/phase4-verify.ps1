# Phase 4 automated verification gate: prompt-to-structured-intent core.
# Everything mechanical is decided here from the test suite's own result file; nothing is read from source comments.
# Roadmap checkpoints:
#   - paraphrased prompts produce equivalent intent
#   - invalid structured output cannot reach the world
#   - the application can explain assumptions simply
#   - ordinary users do not need engineering terminology
# One checkpoint cannot be closed by machine: whether a real language model actually produces equivalent intent for
# paraphrases. That needs model credentials, which only the owner can supply, so it is reported as a HOLD, not a pass.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$build = Join-Path $Root 'builds\windows-x64\release'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$out = Join-Path $Root "docs\results\PHASE4-VERIFICATION-$stamp.json"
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

# 1. run the suite, then read only what it wrote
Push-Location $build
$ctest = & ctest --output-on-failure -R 'unit_intent' 2>&1
$ctestExit = $LASTEXITCODE
Pop-Location
$resultPath = Join-Path $build 'results\unit-intent.json'
if (-not (Test-Path $resultPath)) { "no unit-intent.json produced"; exit 1 }
$J = Get-Content -LiteralPath $resultPath -Raw | ConvertFrom-Json
$names = @{}; foreach ($c in $J.checks) { $names[$c.name] = $c.pass }
$controls = @{}; foreach ($c in $J.detection_controls) { $controls[$c.name] = $c.went_red_as_expected }
$allPass = ($J.summary.fail -eq 0) -and ($J.summary.detection_failures -eq 0) -and ($ctestExit -eq 0)

Gate 'CP1_ordinary_language_becomes_typed_intent' `
  ($allPass -and $names['P4_1_ordinary_prompt_becomes_typed_intent'] -and $names['P4_2_purpose_scale_parts_relationships_present'] -and $names['P4_3_behaviour_time_assumptions_uncertainty_present']) `
  ("purpose, object, scale, parts, relationships, behaviour, time expectations, assumptions and missing information all present; " + $J.summary.checks + " checks, " + $J.summary.fail + " failures")

Gate 'CP2_paraphrases_compare_by_meaning_not_wording' `
  ($allPass -and $names['P4_4_provider_equivalent_paraphrases_have_equal_semantics'] -and $names['P4_8_equivalence_ignores_order_case_spacing_and_confidence'] -and $names['P4_5_source_wording_is_preserved'] -and $controls['F4_8_a_different_request_is_not_equivalent']) `
  'equivalence ignores order, case, spacing and confidence; a genuinely different request is not equivalent; original wording is still kept'

Gate 'CP3_invalid_structured_output_cannot_reach_the_world' `
  ($allPass -and $controls['F4_1_missing_subject_rejected'] -and $controls['F4_2_invalid_confidence_rejected'] -and $controls['F4_3_empty_prompt_never_reaches_provider'] -and $controls['F4_4_provider_failure_is_structured'] -and $controls['F4_5_malformed_provider_output_rejected'] -and $controls['F4_6_markdown_wrapped_model_output_rejected'] -and $controls['F4_7_model_transport_failure_is_structured']) `
  'seven injected faults each rejected with a named error: missing subject, out-of-range confidence, empty prompt, provider failure, malformed output, markdown-wrapped output, transport failure'

Gate 'CP4_assumptions_are_explained_in_ordinary_words' `
  ($allPass -and $names['P4_9_explanation_states_subject_purpose_assumptions_and_gaps'] -and $names['P4_10_explanation_uses_no_engineering_terminology'] -and $controls['F4_9_nothing_understood_explains_nothing']) `
  'explanation names subject, purpose, assumptions and gaps, contains no engineering word from the rejected list and no machine punctuation, and says nothing when nothing was understood'

# 2. the boundary: the model may only return structured intent, never operations on the world
$modelHeader = Get-Content -LiteralPath (Join-Path $Root 'libs\intent\include\nexa\intent\model_provider.hpp') -Raw
$intentLibFiles = Get-ChildItem -LiteralPath (Join-Path $Root 'libs\intent') -Recurse -File -Include *.hpp
$leaks = @()
foreach ($f in $intentLibFiles) {
  $t = Get-Content -LiteralPath $f.FullName -Raw
  foreach ($forbidden in 'nexa/transactions', 'nexa/runtime', 'WorldChangeSet', 'WorldKernel') {
    if ($t -like "*$forbidden*") { $leaks += ($f.Name + ' -> ' + $forbidden) }
  }
}
Gate 'CP5_intent_layer_cannot_touch_the_world' ($leaks.Count -eq 0) `
  ("the intent library names no change set, no kernel and no transaction type; " + $intentLibFiles.Count + ' files scanned')

$dep = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools\validation\check-dependencies.ps1') -Root $Root
Gate 'CP6_dependency_direction_still_one_way' ($LASTEXITCODE -eq 0) (($dep | Select-Object -First 1) -as [string])

# 3. what a machine cannot decide
Hold 'CP7_a_real_language_model_produces_equivalent_intent_for_paraphrases' `
  'language model credentials or a local model the owner approves. Until then only substituted models are exercised, so no claim is made about real model behaviour.'

$R.verdict = if ($R.failures.Count -gt 0) { 'PHASE 4 FAIL' } elseif ($R.holds.Count -gt 0) { 'PHASE 4 CORE PASS - LIVE MODEL HOLD' } else { 'PHASE 4 PASS' }
[System.IO.File]::WriteAllText($out, (($R | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"VERDICT: $($R.verdict)"; "results -> $out"
if ($R.failures.Count -gt 0) { exit 1 } else { exit 0 }
