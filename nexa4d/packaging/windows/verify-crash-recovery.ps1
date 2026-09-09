# Kill the running application and prove the work comes back.
#
# Nothing here is simulated: the packaged application is started, told to make a thing, given time to write its
# recovery file, and then killed with Stop-Process -Force (no exit handler runs, no save on the way out). It is then
# started again with -NexaRecover and photographed, and the world it brings back is compared with the world it had.
param(
  [string]$Root = 'D:\personal project\NEXA-4\nexa4d',
  [string]$Installed = 'D:\personal project\NEXA-4\nexa4d\builds\windows-x64\installed',
  [string]$Sentence = 'Make me a simple three-legged wooden stool about 45 cm high.',
  [int]$RunSeconds = 25
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$exe = Join-Path $Installed 'NexaStudio.exe'
if (-not (Test-Path $exe)) { "no installed application at $exe (run install.cmd first)"; exit 1 }
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$work = Join-Path $Root "builds\ue\crash-recovery-$stamp"
$logs = Join-Path $Root 'builds\ue\logs'
New-Item -ItemType Directory -Force -Path $work, $logs | Out-Null
$recovery = Join-Path $work 'recovery.json'
$startedAt = Get-Date
$report = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); executable = $exe; sentence = $Sentence; recovery_file = $recovery }
foreach ($stale in @(Get-Process -Name 'NexaStudio' -ErrorAction SilentlyContinue)) { Stop-Process -Id $stale.Id -Force -ErrorAction Continue }

# ---- 1. run it, make something, let it write its recovery file, then kill it
# every value here holds spaces, so each is quoted inside one argument string; an array is split on them
$args1 = "-windowed -resx=1280 -resy=720 -nosplash -NexaSay=`"$Sentence`" " +
         "-NexaRecoveryFile=`"$recovery`" -NexaAutosaveSeconds=2 -abslog=`"$logs\crash-run1-$stamp.log`""
$p = Start-Process -FilePath $exe -ArgumentList $args1 -PassThru
$report.pid = $p.Id
$deadline = (Get-Date).AddSeconds($RunSeconds)
while ((Get-Date) -lt $deadline -and -not (Test-Path $recovery)) { Start-Sleep -Milliseconds 500 }
$report.recovery_written = Test-Path $recovery
if ($report.recovery_written) {
  Start-Sleep -Seconds 3                                   # let it keep working past the first save
  $report.recovery_bytes = (Get-Item -LiteralPath $recovery).Length
  Copy-Item -LiteralPath $recovery -Destination (Join-Path $work 'recovery-before-kill.json')
}
# The launcher starts the real process and returns, so killing the launcher alone leaves the application running.
# Everything of that name started at or after this run began is killed, and nothing is allowed to survive.
$living = @(Get-Process -Name 'NexaStudio' -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $startedAt })
$report.processes_found = @($living).Count
# A process that was still starting up survived a single pass, so the kill repeats until nothing of ours is left or
# the time runs out. The requirement is unchanged: no process of ours may survive.
$attempts = 0
do {
  foreach ($proc in @(Get-Process -Name 'NexaStudio' -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $startedAt })) {
    Stop-Process -Id $proc.Id -Force -ErrorAction Continue
  }
  Start-Sleep -Seconds 2
  $stillAlive = @(Get-Process -Name 'NexaStudio' -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $startedAt })
  $attempts++
} while (@($stillAlive).Count -gt 0 -and $attempts -lt 8)
$report.kill_attempts = $attempts
$report.processes_still_alive = @($stillAlive).Count
$report.killed = ($report.processes_found -gt 0 -and $report.processes_still_alive -eq 0)
$report.recovery_survived_the_kill = Test-Path $recovery

# ---- 2. start it again, tell it to bring back what was unfinished, and photograph what it brings back
$args2 = "-windowed -resx=1280 -resy=720 -nosplash -NexaRecover " +
         "-NexaRecoveryFile=`"$recovery`" -NexaCapture=`"$work\after-recovery`" -abslog=`"$logs\crash-run2-$stamp.log`""
$secondStarted = Get-Date
$p2 = Start-Process -FilePath $exe -ArgumentList $args2 -PassThru -Wait
$report.second_run_exit = $p2.ExitCode
# the launcher returns before the application has finished; wait for the real one to write its report and leave
$wait = (Get-Date).AddSeconds(120)
while ((Get-Date) -lt $wait -and @(Get-Process -Name 'NexaStudio' -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $secondStarted }).Count -gt 0) { Start-Sleep -Milliseconds 500 }
$report.second_run_left_nothing_running = @(Get-Process -Name 'NexaStudio' -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $secondStarted }).Count -eq 0
$capture = Join-Path $work 'after-recovery\capture-report.json'
if (Test-Path $capture) {
  $cap = Get-Content -LiteralPath $capture -Raw | ConvertFrom-Json
  $report.recovered = $cap.recovered
  $report.entities_after_recovery = $cap.entities_at_end
  $report.actors_after_recovery = $cap.actors_at_end
  $report.world_after_recovery = $cap.world_path
  $report.shots = @($cap.shots | ForEach-Object { $_.name })
} else { $report.capture_report = 'MISSING' }

# ---- 3. compare what came back with what was there before the kill
$before = Join-Path $work 'recovery-before-kill.json'
if (Test-Path $before) {
  $b = Get-Content -LiteralPath $before -Raw | ConvertFrom-Json
  $report.parts_before_the_kill = @($b.entities).Count
  # not $root: PowerShell variable names are case-insensitive and that would destroy $Root
  $rootEntity = $b.entities | Where-Object { $_.parent -eq 0 } | Select-Object -First 1
  if ($rootEntity -and $rootEntity.state.height_m) { $report.height_before_the_kill = $rootEntity.state.height_m.v }
}
# What the application itself said it brought back, from its own log. entities_at_end is not the measure: the
# capture sequence deliberately generates thousands of extra parts afterwards to time the frame rate.
$run2Log = Join-Path $logs "crash-run2-$stamp.log"
if (Test-Path $run2Log) {
  $said = Select-String -LiteralPath $run2Log -Pattern 'brought back what you were working on: (\d+) parts' | Select-Object -First 1
  if ($said) { $report.parts_brought_back = [int]$said.Matches[0].Groups[1].Value; $report.said_on_starting_again = $said.Line.Trim() }
}
$report.parts_match = ($report.parts_before_the_kill -gt 0 -and $report.parts_before_the_kill -eq $report.parts_brought_back)
$report.verdict = if ($report.recovery_written -and $report.killed -and $report.recovery_survived_the_kill -and
                      $report.recovered -and $report.parts_match -and $report.second_run_left_nothing_running) { 'PASS' } else { 'FAIL' }
$path = Join-Path $Root "docs\results\PHASE11-CRASH-RECOVERY-$stamp.json"
[System.IO.File]::WriteAllText($path, (($report | ConvertTo-Json -Depth 6) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"verdict: $($report.verdict) | written=$($report.recovery_written) killed=$($report.killed) processes=$($report.processes_found) survived=$($report.recovery_survived_the_kill) recovered=$($report.recovered) parts $($report.parts_before_the_kill) -> $($report.parts_brought_back)"
"results -> $path"
"D_free_GB: $([math]::Round((Get-PSDrive D).Free/1GB,2))"
if ($report.verdict -ne 'PASS') { exit 1 }
