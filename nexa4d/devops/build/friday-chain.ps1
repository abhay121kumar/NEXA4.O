# The Friday check chain (board cell C1-W1-DO, programme plan 2026-09-29): one script that proves the week's tree is
# healthy before the owner's review and commit, and writes one status block for the weekly file.
#
#   1. native build and every native test suite      devops/build/configure-and-build.ps1
#   2. the dependency contract                        qa/tools/check-dependencies.ps1
#   3. the Studio build and its in-engine automation  devops/build/ue-build-and-test.ps1 -SkipCapture
#
# Each step runs as its own process, so a step that exits cannot end the chain. The marker is written in a finally
# block, so a watcher is told the chain ended however it ended. Everything is written on D: under logs/build.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File devops\build\friday-chain.ps1
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Logs = Join-Path $N4 'logs\build'
New-Item -ItemType Directory -Force -Path $Logs | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = Join-Path $Logs "friday-chain-$stamp.log"
$Block = Join-Path $Logs "friday-chain-$stamp.md"
$Mark = Join-Path $Logs 'friday-chain.done'
$host.UI.RawUI.WindowTitle = 'NEXA Friday check chain'
# Resource limits (2026-10-02): this machine has 12 cores and 16 GB. Unlimited, ninja ran about 14 header-heavy compiles at
# once and the memory ran out, which crashed VS Code. native-build.ps1 always capped it (6); this chain did not.
# 4 at a time leaves room for VS Code; every step also runs at below-normal priority, which its children inherit.
$env:CMAKE_BUILD_PARALLEL_LEVEL = '4'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
function Say([string]$m) { $line = "[$(Get-Date -Format 'HH:mm:ss')] $m"; Write-Host $line; Add-Content -LiteralPath $Log -Value $line -Encoding utf8 }

# one step: its own process, its own output file, its exit code and how long it took
function Step([string]$Name, [string]$Script, [string[]]$Extra) {
  $out = Join-Path $Logs "friday-chain-$stamp-$Name.txt"
  $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$Script`"") + $Extra
  Say "step $Name : $Script $($Extra -join ' ')"
  $t0 = Get-Date
  $p = Start-Process powershell -ArgumentList $argList -PassThru -NoNewWindow -RedirectStandardOutput $out -RedirectStandardError "$out.err"
  $null = $p.Handle   # opened now, so ExitCode is still readable after the process ends
  try { $p.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::BelowNormal } catch { Say "step $Name : could not lower priority ($_)" }
  $p.WaitForExit()
  $secs = [int]((Get-Date) - $t0).TotalSeconds
  $text = (Get-Content -LiteralPath $out -Raw -Encoding UTF8 -ErrorAction SilentlyContinue) + (Get-Content -LiteralPath "$out.err" -Raw -Encoding UTF8 -ErrorAction SilentlyContinue)
  Say "step $Name : exit $($p.ExitCode) after $secs s (output $out)"
  return [pscustomobject]@{ Name = $Name; Exit = $p.ExitCode; Seconds = $secs; Text = $text; Out = $out }
}

$rows = @(); $overall = 'FAILED'; $t0Chain = Get-Date
try {
  Say "Friday check chain $stamp"
  $n = Step 'native' (Join-Path $N4 'devops\build\configure-and-build.ps1') @()
  $nt = [regex]::Match($n.Text, '(\d+)% tests passed(?:, (\d+) tests failed)? out of (\d+)')
  $nativeFailed = if ($nt.Success -and $nt.Groups[2].Success) { [int]$nt.Groups[2].Value } else { 0 }
  $nativeLine = if ($nt.Success) { "$([int]$nt.Groups[3].Value - $nativeFailed) of $($nt.Groups[3].Value) suites passed" } else { 'no test summary found' }
  $failedSuites = @([regex]::Matches($n.Text, '\d+ - (\S+) \(Failed\)') | ForEach-Object { $_.Groups[1].Value })
  if ($failedSuites.Count -gt 0) { $nativeLine += "; failed: $($failedSuites -join ', ')" }
  $rows += [pscustomobject]@{ Step = 'native build + tests'; Exit = $n.Exit; Seconds = $n.Seconds; Result = $nativeLine }

  $d = Step 'dependencies' (Join-Path $N4 'qa\tools\check-dependencies.ps1') @()
  $dm = [regex]::Match($d.Text, 'files=(\d+) violations=(\d+)')
  $depLine = if ($dm.Success) { "$($dm.Groups[1].Value) files, $($dm.Groups[2].Value) violations" } else { 'no checker summary found' }
  $depOk = $dm.Success -and $dm.Groups[2].Value -eq '0'
  $rows += [pscustomobject]@{ Step = 'dependency contract'; Exit = $d.Exit; Seconds = $d.Seconds; Result = $depLine }

  $u = Step 'studio' (Join-Path $N4 'devops\build\ue-build-and-test.ps1') @('-SkipCapture')
  # the Unreal script writes its run record into docs/results; a chain run is not a result to commit, so it goes
  # beside the chain's own log
  Get-ChildItem -LiteralPath (Join-Path $N4 'docs\results') -Filter 'PHASE3-UE-RUN-*.json' -ErrorAction SilentlyContinue |
    Where-Object { $_.LastWriteTime -ge $t0Chain } | ForEach-Object { Move-Item -LiteralPath $_.FullName -Destination (Join-Path $Logs "friday-chain-$stamp-$($_.Name)") -Force }
  $um = [regex]::Match($u.Text, 'tests: succeeded=(\d+) failed=(\d+) total=(\d*)')
  # counted from the listed results: the report's own "succeeded" leaves out a test that passed with declared expected errors
  $okTests = ([regex]::Matches($u.Text, '\[Success\] ')).Count; $badTests = ([regex]::Matches($u.Text, '\[Fail(ed)?\] ')).Count
  $ueLine = if ($um.Success) { "build exit 0; automation $okTests of $($okTests + $badTests) succeeded, $badTests failed" } elseif ($u.Text -match 'BUILD FAILED') { 'Studio build FAILED' } else { 'no automation report found' }
  $failedTests = @([regex]::Matches($u.Text, '\[(Fail|Failed)\] (\S+)') | ForEach-Object { $_.Groups[2].Value })
  if ($failedTests.Count -gt 0) { $ueLine += "; failed: $($failedTests -join ', ')" }
  $rows += [pscustomobject]@{ Step = 'Studio build + automation'; Exit = $u.Exit; Seconds = $u.Seconds; Result = $ueLine }

  $allOk = ($n.Exit -eq 0) -and $nt.Success -and ($nativeFailed -eq 0) -and $depOk -and ($u.Exit -eq 0) -and $um.Success -and ($badTests -eq 0) -and ($um.Groups[2].Value -eq '0')
  $overall = if ($allOk) { 'PASSED' } else { 'FAILED' }
} catch {
  Say "CHAIN ERROR: $_"
} finally {
  $md = @("**Friday check chain ${stamp}: $overall**", '', '| step | exit | seconds | result |', '|---|---|---|---|')
  foreach ($r in $rows) { $md += "| $($r.Step) | $($r.Exit) | $($r.Seconds) | $($r.Result) |" }
  $md += ''; $md += "Log: ``logs/build/friday-chain-$stamp.log``."
  Set-Content -LiteralPath $Block -Value ($md -join "`n") -Encoding utf8
  Say "STATUS: $overall - block $Block"
  Set-Content -LiteralPath $Mark -Value "$overall | $stamp | $Block" -Encoding utf8
}
