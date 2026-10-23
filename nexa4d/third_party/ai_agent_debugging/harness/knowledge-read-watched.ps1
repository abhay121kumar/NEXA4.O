# Agent harness: NEXA's model reads the downloaded sources for some parts (machine-learning/knowledge/tools/
# read_requirements.py) in a visible window that closes itself; log under third_party\ai_agent_debugging\logs, the
# marker written in finally (2026-10-22).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\knowledge-read-watched.ps1 -Parts "chimney,window"
param([string]$Parts = '', [string]$Understanding = '', [string]$Model = '7b')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$LogDir = "$Root\third_party\ai_agent_debugging\logs"
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = "$LogDir\knowledge-read-$stamp.log"
$Mark = "$LogDir\knowledge-read.done"
$host.UI.RawUI.WindowTitle = "NEXA reads the sources: $(if ($Understanding) { 'every part of ' + (Split-Path $Understanding -Leaf) } else { $Parts })"
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$code = -1
try {
  Set-Location -LiteralPath $Root
  $args2 = @("$Root\machine-learning\knowledge\tools\read_requirements.py", '--model', $Model)
  if ($Understanding) { $args2 += @('--understanding', $Understanding) }   # every part of that thing, whatever it is
  foreach ($p in ($Parts -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })) { $args2 += @('--part', $p) }
  & 'C:\Python313\python.exe' @args2 2>&1 | ForEach-Object { Write-Host $_; Add-Content -LiteralPath $Log -Value $_ -Encoding utf8 }
  $code = $LASTEXITCODE
} catch {
  Add-Content -LiteralPath $Log -Value "HARNESS ERROR: $_" -Encoding utf8
} finally {
  Set-Content -LiteralPath $Mark -Value "exit $code log=$Log" -Encoding utf8
}
