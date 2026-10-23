# Agent harness: the native build and every native test suite, in a visible window that closes itself when done.
# The marker is written in finally, so a watcher is told the build ended however it ended. Everything stays on D:.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\native-build-watched.ps1 [-Parallel 2]
#
# -Parallel: compiles at a time (default 4). 2026-10-22: with four, each about 2 GB, and the usual desktop open, the
# 16 GB filled and the compilers were paged - one file took 30 minutes; two fit.
param([int]$Parallel = 4)
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Dir = Join-Path $N4 'third_party\ai_agent_debugging\logs\build'
New-Item -ItemType Directory -Force -Path $Dir | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = Join-Path $Dir "native-$stamp.log"
$Mark = Join-Path $Dir 'native.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA native build and tests (agent)'
# four compiles at a time by default, below normal priority: room left for VS Code (2026-10-02, the chain's own limits)
$env:CMAKE_BUILD_PARALLEL_LEVEL = "$Parallel"
$exit = -1
try {
  Write-Host "native build and tests $stamp -> $Log"
  $p = Start-Process powershell -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$N4\devops\build\configure-and-build.ps1`"") -PassThru -NoNewWindow -RedirectStandardOutput $Log -RedirectStandardError "$Log.err"
  $null = $p.Handle
  try { $p.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::BelowNormal } catch { }
  $p.WaitForExit()
  $exit = $p.ExitCode
  Write-Host "exit $exit"
} finally {
  Set-Content -LiteralPath $Mark -Value "exit=$exit log=$Log" -Encoding utf8
}
