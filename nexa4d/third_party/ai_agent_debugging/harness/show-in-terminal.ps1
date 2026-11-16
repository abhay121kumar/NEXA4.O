# Agent harness (2026-11-16): runs one script of the AI agent in a terminal window the owner can SEE, so the owner
# always knows what is running on the PC and how far it is (the owner, 2026-11-16: "foreground means in the ui i can see
# the terminal which ever you are running the script for long time"; the day before, a job started out of sight crashed
# Windows, mistake 257). Every line the script prints is shown in the window as it comes and written to a log on D:;
# the window says what runs and since when, and closes by itself a few seconds after the script ends. A marker beside
# the log is written in finally, so whoever waits is told the run ended however it ended.
#
# The agent starts it with Start-Process (a normal, visible window - never hidden or minimised) and waits for it in the
# same command (Wait-Process with a time limit); nothing is left running in the background.
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\show-in-terminal.ps1 `
#     -Title "what runs, in plain words" -Script "<the .ps1 to run>" -Log "<a log file on D:>"
param(
  [Parameter(Mandatory = $true)][string]$Title,
  [Parameter(Mandatory = $true)][string]$Script,
  [Parameter(Mandatory = $true)][string]$Log
)
$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$host.UI.RawUI.WindowTitle = "NEXA (AI agent): $Title"
$marker = "$Log.done"
if (Test-Path -LiteralPath $marker) { Remove-Item -LiteralPath $marker -Force }
New-Item -ItemType Directory -Force -Path (Split-Path $Log -Parent) | Out-Null
$startedAt = Get-Date
$utf8 = New-Object System.Text.UTF8Encoding($false)
function Show-Line([string]$Line, [string]$Colour = '') {
  if ($Colour) { Write-Host $Line -ForegroundColor $Colour } else { Write-Host $Line }
  [System.IO.File]::AppendAllText($Log, $Line + "`r`n", $utf8)
}
[System.IO.File]::WriteAllText($Log, '', $utf8)
Show-Line "NEXA, started by the AI agent: $Title" 'Cyan'
Show-Line "started $($startedAt.ToString('yyyy-MM-dd HH:mm:ss')); script: $Script" 'Cyan'
Show-Line "this window closes by itself when the script ends; its lines are also kept in $Log" 'Cyan'
Show-Line ('-' * 100)
$ended = 'did not finish'
try {
  if (-not (Test-Path -LiteralPath $Script)) { throw "the script is not there: $Script" }
  & $Script 2>&1 | ForEach-Object { Show-Line "$_" }
  $ended = "ended, exit code $LASTEXITCODE"
} catch {
  $ended = "stopped with an error: $($_.Exception.Message)"
  Show-Line $ended 'Red'
} finally {
  $took = [int]((Get-Date) - $startedAt).TotalSeconds
  Show-Line ('-' * 100)
  Show-Line "$ended after $took s, at $((Get-Date).ToString('HH:mm:ss'))" 'Cyan'
  [System.IO.File]::WriteAllText($marker, "$ended after $took s | log $Log", $utf8)
  Start-Sleep -Seconds 4
}
