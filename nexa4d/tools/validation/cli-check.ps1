# The command line, exercised as a person would use it: make a thing, look at it, change it, ask about it, take a
# change back, and be refused where refusal is right. Every assertion is about what the executable printed and the
# code it exited with, not about internals.
#
#   powershell -File tools/validation/cli-check.ps1
param([string]$Root = 'D:\personal project\NEXA-4\nexa4d')
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$nexa = Join-Path $Root 'builds\windows-x64\release\bin\nexa.exe'
if (-not (Test-Path $nexa)) { "no nexa.exe at $nexa (build first)"; exit 1 }
$work = Join-Path $Root 'builds\tmp\cli-check'
New-Item -ItemType Directory -Force -Path $work | Out-Null
$world = Join-Path $work 'thing.json'
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$checks = @()

function Check([string]$Name, [string[]]$Arguments, [int]$WantedExit, [string[]]$WantedText) {
  $output = (& $nexa @Arguments 2>&1 | Out-String)
  $code = $LASTEXITCODE
  $missing = @($WantedText | Where-Object { $output -notlike "*$_*" })
  $ok = ($code -eq $WantedExit) -and (@($missing).Count -eq 0)
  $script:checks += [ordered]@{
    name = $Name; said = ($Arguments -join ' '); exit = $code; wanted_exit = $WantedExit
    missing_words = $missing; pass = $ok; output = $output.Trim()
  }
  "{0,-4} {1}" -f $(if ($ok) { 'ok' } else { 'FAIL' }), $Name
}

Check 'a sentence makes a thing' @('create', 'Make me a simple three-legged wooden stool about 45 cm high.', $world) 0 @('Made 6 parts', 'stool')
Check 'it can be looked at' @('inspect', $world) 0 @('seat', 'leg 1', 'foot ring')
Check 'a part can be looked at on its own' @('inspect', $world, 'seat') 0 @('seat')
Check 'it can be played' @('play', $world) 0 @('finished')
Check 'ordinary words change it and name the consequences' @('modify', $world, 'make it taller') 0 @('The height of stool: 45 cm to 54 cm', 'This also changes', 'leg 1')
Check 'a part can be changed on its own' @('modify', $world, 'make the seat wider') 0 @('The width of seat')
Check 'a question is answered, not treated as a change' @('modify', $world, 'what is it made of?') 0 @('made of wood')
Check 'how tall it is, in ordinary units' @('modify', $world, 'how tall is it?') 0 @('54 cm')
Check 'a change can be taken back' @('modify', $world, 'undo that') 0 @('Taken back')
Check 'an impossible size is refused in the limits own words' @('modify', $world, 'make it 5 m tall') 2 @('would not be a stool')
Check 'a part that is not there is named' @('modify', $world, 'make the cushion wider') 2 @('cushion')
Check 'a thing it cannot make is refused by name' @('create', 'Make me a bicycle wheel that spins.', (Join-Path $work 'wheel.json')) 2 @('bicycle wheel')
Check 'a word it does not know is named' @('modify', $world, 'frobnicate the seat') 2 @('frobnicate')

$report = [ordered]@{
  schema = 'nexa.cli-check.v1'
  run_utc = (Get-Date).ToUniversalTime().ToString('o')
  executable = $nexa
  checks = $checks
  passed = @($checks | Where-Object { $_.pass }).Count
  total = @($checks).Count
}
$report.verdict = if ($report.passed -eq $report.total) { 'PASS' } else { 'FAIL' }
$path = Join-Path $Root "docs\results\CLI-CHECK-$stamp.json"
[System.IO.File]::WriteAllText($path, (($report | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
""
"$($report.verdict): $($report.passed)/$($report.total)"
"results -> $path"
if ($report.verdict -ne 'PASS') { exit 1 }
