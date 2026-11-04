# Agent harness: the language-model baseline (machine-learning/language/tools/eval_base_model.py) in a visible window
# that closes itself; output under third_party\ai_agent_debugging\logs, the marker written in finally (2026-10-21).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\lm-eval-watched.ps1 -Models "7b,3b" -Split test [-Python <python.exe>]
#
# Which Python runs it is said, never assumed (2026-10-30, checkpoint 9 of the owner's review): -Python, else NEXA_PYTHON,
# else the Python inside the repository on D:. A Python on C: is used only when the owner names it with -Python, and the
# log says which one ran; the temporary folder is on D: either way.
param([string]$Models = '7b', [string]$Split = 'test', [string]$Python = '')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$LogDir = "$Root\third_party\ai_agent_debugging\logs"
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = "$LogDir\lm-eval-$stamp.log"
$Mark = "$LogDir\lm-eval.done"
$Py = if ($Python) { $Python } elseif ($env:NEXA_PYTHON) { $env:NEXA_PYTHON } else { 'D:\personal project\NEXA-4\.tools\python-embed\python.exe' }
$env:TMP = "$Root\builds\tmp"; $env:TEMP = $env:TMP; New-Item -ItemType Directory -Force -Path $env:TMP | Out-Null
$host.UI.RawUI.WindowTitle = "NEXA language baseline: $Models on $Split"
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$codes = @()
try {
  Set-Location -LiteralPath $Root
  Add-Content -LiteralPath $Log -Value "python: $Py" -Encoding utf8
  foreach ($m in ($Models -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })) {
    Add-Content -LiteralPath $Log -Value "model $m split $Split $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
    & $Py "$Root\machine-learning\language\tools\eval_base_model.py" --model $m --split $Split 2>&1 | ForEach-Object { Write-Host $_; Add-Content -LiteralPath $Log -Value $_ -Encoding utf8 }
    $codes += "$m=$LASTEXITCODE"
    # the evaluator stops the runtime it started; any llama-server still running is only reported (it may be the Studio's)
    $left = Get-Process llama-server -ErrorAction SilentlyContinue
    if ($left) { Add-Content -LiteralPath $Log -Value "llama-server running after $m (pid $($left.Id -join ',')); not touched" -Encoding utf8 }
  }
} catch {
  Add-Content -LiteralPath $Log -Value "HARNESS ERROR: $_" -Encoding utf8
} finally {
  Set-Content -LiteralPath $Mark -Value "exit $($codes -join ' ') log=$Log" -Encoding utf8
}
