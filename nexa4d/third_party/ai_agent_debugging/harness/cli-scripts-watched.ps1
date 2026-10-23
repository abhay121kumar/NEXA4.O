# Agent harness: the frozen CLI scripts one after another (asking v2, the owner's run of 18:51, conversation,
# modification, timeline), in a visible window that closes itself; one log line per script with its exit and last line,
# and the marker written in finally, so a watcher is told it ended however it ended (2026-10-22).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\cli-scripts-watched.ps1
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Dir = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness'
New-Item -ItemType Directory -Force -Path $Dir | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = Join-Path $Dir "cli-scripts-$stamp.log"
$Mark = Join-Path $Dir 'cli-scripts.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA frozen CLI scripts (agent)'
$failed = 0
try {
  foreach ($name in @('cli-asking', 'cli-owner-run-1851', 'cli-conversation', 'cli-modification', 'cli-timeline')) {
    $script = Join-Path $N4 "qa\tools\$name.ps1"
    $out = Join-Path $Dir "cli-scripts-$stamp-$name.txt"
    $t0 = Get-Date
    $p = Start-Process powershell -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$script`"") -PassThru -NoNewWindow -RedirectStandardOutput $out -RedirectStandardError "$out.err"
    $null = $p.Handle
    try { $p.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::BelowNormal } catch { }
    $p.WaitForExit()
    $last = (Get-Content -LiteralPath $out -Encoding UTF8 -ErrorAction SilentlyContinue | Select-Object -Last 1)
    if ($p.ExitCode -ne 0) { $failed++ }
    Add-Content -LiteralPath $Log -Value "$name exit=$($p.ExitCode) seconds=$([int]((Get-Date) - $t0).TotalSeconds) | $last" -Encoding utf8
  }
} catch {
  Add-Content -LiteralPath $Log -Value "HARNESS ERROR: $_" -Encoding utf8
} finally {
  Set-Content -LiteralPath $Mark -Value "failed=$failed log=$Log" -Encoding utf8
}
