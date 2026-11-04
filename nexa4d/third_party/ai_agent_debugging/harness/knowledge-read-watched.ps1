# Agent harness: NEXA's model reads the downloaded sources for some parts (machine-learning/knowledge/tools/
# read_requirements.py) in a visible window that closes itself; log under third_party\ai_agent_debugging\logs, the
# marker written in finally (2026-10-22).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\knowledge-read-watched.ps1 -Parts "chimney,window" [-Python <python.exe>]
#
# Which Python runs it is said, never assumed (2026-10-30, checkpoint 9 of the owner's review): -Python, else NEXA_PYTHON,
# else the Python inside the repository on D:. The reader needs scikit-learn, which no Python on D: has yet; a run that
# finds it missing says so in the log and reads nothing. A Python on C: runs only when the owner names it with -Python
# (as for the reading of 2026-10-30 12:32), and the log says which one ran; the temporary folder is on D: either way.
param([string]$Parts = '', [string]$Understanding = '', [string]$Model = '7b', [string]$Python = '')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$LogDir = "$Root\third_party\ai_agent_debugging\logs"
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = "$LogDir\knowledge-read-$stamp.log"
$Mark = "$LogDir\knowledge-read.done"
$Py = if ($Python) { $Python } elseif ($env:NEXA_PYTHON) { $env:NEXA_PYTHON } else { 'D:\personal project\NEXA-4\.tools\python-embed\python.exe' }
$env:TMP = "$Root\builds\tmp"; $env:TEMP = $env:TMP; New-Item -ItemType Directory -Force -Path $env:TMP | Out-Null
$host.UI.RawUI.WindowTitle = "NEXA reads the sources: $(if ($Understanding) { 'every part of ' + (Split-Path $Understanding -Leaf) } else { $Parts })"
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$code = -1
try {
  Set-Location -LiteralPath $Root
  $args2 = @("$Root\machine-learning\knowledge\tools\read_requirements.py", '--model', $Model)
  if ($Understanding) { $args2 += @('--understanding', $Understanding) }   # every part of that thing, whatever it is
  foreach ($p in ($Parts -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })) { $args2 += @('--part', $p) }
  Add-Content -LiteralPath $Log -Value "python: $Py" -Encoding utf8
  & $Py -c "import sklearn" 2>$null
  if ($LASTEXITCODE -ne 0) {
    Add-Content -LiteralPath $Log -Value "the Python at $Py has no scikit-learn, which the reader needs; nothing was read. Name one that has it with -Python." -Encoding utf8
    $code = 2
  } else {
    & $Py @args2 2>&1 | ForEach-Object { Write-Host $_; Add-Content -LiteralPath $Log -Value $_ -Encoding utf8 }
    $code = $LASTEXITCODE
  }
} catch {
  Add-Content -LiteralPath $Log -Value "HARNESS ERROR: $_" -Encoding utf8
} finally {
  Set-Content -LiteralPath $Mark -Value "exit $code log=$Log" -Encoding utf8
}
