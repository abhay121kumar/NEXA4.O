# Agent harness: the frozen modification script through the CLI (qa/tools/cli-modification.ps1) in a visible window that
# closes itself, with a marker written in finally, so a watcher is told it ended however it ended.
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Dir = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness'
New-Item -ItemType Directory -Force -Path $Dir | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = Join-Path $Dir "cli-modification-$stamp.log"
$Mark = Join-Path $Dir 'cli-modification.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA CLI modification script (agent)'
$exit = -1
try {
  $p = Start-Process powershell -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$N4\qa\tools\cli-modification.ps1`"") -PassThru -NoNewWindow -RedirectStandardOutput $Log -RedirectStandardError "$Log.err"
  $null = $p.Handle
  try { $p.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::BelowNormal } catch { }
  $p.WaitForExit()
  $exit = $p.ExitCode
} finally {
  Set-Content -LiteralPath $Mark -Value "exit=$exit log=$Log" -Encoding utf8
}
