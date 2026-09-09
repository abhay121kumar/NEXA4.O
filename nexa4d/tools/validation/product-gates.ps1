# The product gates. One gate per phase, each asking what a person would get, not whether the framework runs.
#
# A gate passes only on evidence that already exists: a results file from a run, a picture from a run, a package on
# disk. This script never runs a test itself and never decides a verdict from an intention. Anything missing is
# reported as missing, which is a failure of the gate, not a reason to soften it.
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$results = Join-Path $Root 'builds\windows-x64\release\results'
$docs = Join-Path $Root 'docs\results'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')

function Newest([string]$dir, [string]$pattern) {
  $f = Get-ChildItem -LiteralPath $dir -Filter $pattern -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if ($f) { return $f.FullName }
  return $null
}
function ReadJson([string]$path) {
  if (-not $path -or -not (Test-Path $path)) { return $null }
  return Get-Content -LiteralPath $path -Raw | ConvertFrom-Json
}
# every check green and every detection control red: a suite that cannot fail proves nothing
function SuiteVerdict($json) {
  if (-not $json) { return @{ ok = $false; why = 'no results file' } }
  $failed = @($json.checks | Where-Object { -not $_.pass })
  $blind = @($json.detection_controls | Where-Object { -not $_.went_red_as_expected })
  $ok = (@($json.checks).Count -gt 0) -and (@($failed).Count -eq 0) -and (@($blind).Count -eq 0)
  $why = "checks $((@($json.checks) | Where-Object { $_.pass }).Count)/$(@($json.checks).Count), controls red $((@($json.detection_controls) | Where-Object { $_.went_red_as_expected }).Count)/$(@($json.detection_controls).Count)"
  if (@($failed).Count -gt 0) { $why += "; failed: " + (($failed | Select-Object -First 3 | ForEach-Object { $_.name }) -join ', ') }
  if (@($blind).Count -gt 0) { $why += "; blind control: " + (($blind | Select-Object -First 3 | ForEach-Object { $_.name }) -join ', ') }
  return @{ ok = $ok; why = $why }
}

$gates = [ordered]@{}

# ---- Phase 4: does it understand what a person said, and name what it did not?
$interp = ReadJson (Join-Path $results 'unit-interpreter.json')
$v = SuiteVerdict $interp
$gates['phase4_the_sentence_is_understood_and_what_is_not_understood_is_named'] = [ordered]@{
  question = 'Does an ordinary sentence become a described intent, with unknown words named rather than swallowed?'
  evidence = 'builds/windows-x64/release/results/unit-interpreter.json'
  detail = $v.why; verdict = if ($v.ok) { 'PASS' } else { 'FAIL' }
}

# ---- Phase 5 and 6: is what comes out a thing, made in stages, that holds together?
$templates = ReadJson (Join-Path $results 'unit-templates.json')
$creation = ReadJson (Join-Path $results 'unit-creation.json')
$vt = SuiteVerdict $templates; $vc = SuiteVerdict $creation
$gates['phase5_6_a_thing_with_real_parts_appears_and_refines'] = [ordered]@{
  question = 'Do the numbers in the sentence become named parts, rules between them, and an assembly in time?'
  evidence = 'unit-templates.json, unit-creation.json'
  detail = "templates: $($vt.why); synthesis: $($vc.why)"
  verdict = if ($vt.ok -and $vc.ok) { 'PASS' } else { 'FAIL' }
}

# ---- Phase 7: can a person change it by saying so?
$conv = ReadJson (Join-Path $results 'unit-conversation.json')
$v = SuiteVerdict $conv
$gates['phase7_it_changes_when_a_person_says_so_and_says_what_else_changed'] = [ordered]@{
  question = 'Do ordinary sentences change the thing, name the consequences, answer questions, and refuse plainly?'
  evidence = 'builds/windows-x64/release/results/unit-conversation.json'
  detail = $v.why; verdict = if ($v.ok) { 'PASS' } else { 'FAIL' }
}

# ---- Phase 9: unseen sentences, scored on the outcome, with the answers held back
$acc = ReadJson (Join-Path $results 'acceptance-report.json')
$accSuite = SuiteVerdict (ReadJson (Join-Path $results 'acceptance.json'))
$accOk = $false; $accWhy = 'no acceptance report'
if ($acc) {
  $s = $acc.summary
  $accOk = ($s.wrong -eq 0) -and ($s.made_right -eq $s.supported_cases) -and ($s.changed_right -eq $s.supported_cases) -and
           ($s.refused_honestly -eq $s.unsupported_cases) -and ($s.supported_cases -gt 0) -and ($s.unsupported_cases -gt 0)
  $accWhy = "supported $($s.made_right)/$($s.supported_cases) made right, $($s.changed_right)/$($s.supported_cases) changed right; unsupported refused by name $($s.refused_honestly)/$($s.unsupported_cases); wrong $($s.wrong); $($accSuite.why)"
}
$gates['phase9_sentences_it_has_never_seen'] = [ordered]@{
  question = 'On sentences written after the code was frozen, whose expected answers are never shown to the pipeline, does it make the right thing or refuse by name?'
  evidence = 'tests/prompts/ACCEPTANCE-PROMPTS-v1.json, results/acceptance-report.json'
  detail = $accWhy; verdict = if ($accOk) { 'PASS' } else { 'FAIL' }
}

# ---- Phase 10: the running application, judged on its own pictures and its own tests
$studioTests = Newest (Join-Path $Root 'builds\ue\logs') 'tests-*.log'
$passed = 0; $failed = 0
if ($studioTests) {
  $text = Get-Content -LiteralPath $studioTests -Raw
  $passed = ([regex]::Matches($text, 'Result=\{Success\}')).Count
  $failed = ([regex]::Matches($text, 'Result=\{Fail\}')).Count
}
$spoken = Join-Path $Root 'builds\ue\spoken-stool-2\capture-report.json'
$spokenReport = ReadJson $spoken
$spokenOk = $spokenReport -and $spokenReport.load_error -eq '' -and $spokenReport.then_applied -eq $true -and $spokenReport.timeline_duration_s -gt 0 -and
             $spokenReport.own_surface_material -eq $true
$gates['phase10_a_person_types_a_sentence_and_watches_the_thing_appear_and_change'] = [ordered]@{
  question = 'In the running application, does a typed sentence make the thing, and another sentence change it, with the interface showing what happened?'
  evidence = 'builds/ue/spoken-stool-2/{t0,tEnd,after,ui}.png, in-engine automation log'
  detail = "in-engine checks: $passed passed, $failed failed; spoken run: made and changed = $spokenOk, timeline $($spokenReport.timeline_duration_s) s, own surface material = $($spokenReport.own_surface_material)"
  verdict = if ($passed -gt 0 -and $failed -eq 0 -and $spokenOk) { 'PASS' } else { 'FAIL' }
}

# ---- Phase 11: something a person can install, run, kill, and start again
$pkg = ReadJson (Newest $docs 'PHASE11-PACKAGE-*.json')
$crash = ReadJson (Newest $docs 'PHASE11-CRASH-RECOVERY-*.json')
$archive = if ($pkg) { $pkg.archive } else { $null }
$exeThere = $archive -and (Test-Path (Join-Path $archive 'NexaStudio.exe'))
$installThere = $archive -and (Test-Path (Join-Path $archive 'install.cmd')) -and (Test-Path (Join-Path $archive 'uninstall.cmd')) -and (Test-Path (Join-Path $archive 'release.json'))
$recovered = $crash -and $crash.verdict -eq 'PASS'
# A package that cooked without the plugin's surface material still ran and still photographed plausibly, so the
# packaged run must say for itself that the real material was inside the package.
$packagedRun = ReadJson (Join-Path $Root 'builds\ue\packaged-run\capture-report.json')
$packagedSurfaceOk = $packagedRun -and $packagedRun.own_surface_material -eq $true
$gates['phase11_it_can_be_installed_run_killed_and_started_again'] = [ordered]@{
  question = 'Is there a package a person can install and run without the engine, and does killing it cost no more than the last few seconds of work?'
  evidence = "$archive, PHASE11-CRASH-RECOVERY-*.json"
  detail = "package $($pkg.files) files $([math]::Round($pkg.bytes/1MB)) MB, signed=$($pkg.signed); executable present=$exeThere; installer, uninstaller and manifest present=$installThere; own surface material in the package=$packagedSurfaceOk; kill and recover verdict=$($crash.verdict) (parts $($crash.parts_before_the_kill) -> $($crash.parts_brought_back), processes killed $($crash.processes_found), survivors $($crash.processes_still_alive))"
  verdict = if ($exeThere -and $installThere -and $recovered -and $packagedSurfaceOk) { 'PASS' } else { 'FAIL' }
}

# ---- the command line: the same product without a window
$cli = ReadJson (Newest $docs 'CLI-CHECK-*.json')
$gates['the_same_thing_works_without_a_window'] = [ordered]@{
  question = 'Does the command line make, show, change, answer and refuse the same way the application does?'
  evidence = 'docs/results/CLI-CHECK-*.json, tools/validation/cli-check.ps1'
  detail = if ($cli) { "$($cli.passed)/$($cli.total) checks, verdict $($cli.verdict)" } else { 'no cli check has been run' }
  verdict = if ($cli -and $cli.verdict -eq 'PASS') { 'PASS' } else { 'FAIL' }
}

# ---- a person can take hold of the world and turn it
# The camera was never the broken part: the input never reached it. This gate drives synthetic pointer events through
# the real Slate path - hit testing, capture, the tool rail, the camera - and fails if a drag moves nothing. It
# carries its own positive control, so a suite that delivered no events at all reports FAIL instead of looking green.
$cam = ReadJson (Join-Path $Root 'docs/results/CAMERA-ACCEPTANCE.json')
$camDetail = if ($cam) { ($cam.tests | ForEach-Object { "$($_.test)=$(if ($_.pass) { 'pass' } else { 'FAIL' })" }) -join '; ' } else { 'the camera acceptance run has not been made' }
$gates['a_person_can_take_hold_of_the_world_and_turn_it'] = [ordered]@{
  question = 'Can a person grab the world and look at it from any angle, while the interface still takes its own input?'
  evidence = 'docs/results/CAMERA-ACCEPTANCE.json, driven through Slate by -NexaCameraTest'
  detail = "$($cam.passed)/$($cam.total): $camDetail"
  verdict = if ($cam -and $cam.verdict -eq 'PASS') { 'PASS' } else { 'FAIL' }
}

# ---- the one-way dependency contract holds
$depOut = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools\validation\check-dependencies.ps1') 2>&1 | Out-String
$depOk = $depOut -match 'violations=0'
$gates['the_libraries_still_depend_only_one_way'] = [ordered]@{
  question = 'Does every library still include only what it is allowed to include?'
  evidence = 'tools/validation/check-dependencies.ps1'
  detail = ($depOut.Trim() -split "`n" | Select-Object -Last 1)
  verdict = if ($depOk) { 'PASS' } else { 'FAIL' }
}

$report = [ordered]@{
  schema = 'nexa.product-gates.v1'
  run_utc = (Get-Date).ToUniversalTime().ToString('o')
  note = 'A product gate asks what a person would get. A framework test passing is not a phase passing.'
  gates = $gates
}
$failedGates = @($gates.Keys | Where-Object { $gates[$_].verdict -ne 'PASS' })
$report.passed = @($gates.Keys).Count - @($failedGates).Count
$report.failed = @($failedGates).Count
$report.verdict = if (@($failedGates).Count -eq 0) { 'ALL PRODUCT GATES PASS' } else { 'FAILED: ' + ($failedGates -join ', ') }
$path = Join-Path $docs "PRODUCT-GATES-$stamp.json"
[System.IO.File]::WriteAllText($path, (($report | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
foreach ($k in $gates.Keys) { "{0,-6} {1}" -f $gates[$k].verdict, $k }
""
$report.verdict
"results -> $path"
if (@($failedGates).Count -gt 0) { exit 1 }
