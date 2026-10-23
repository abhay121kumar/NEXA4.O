# Agent harness: the language-model baseline (machine-learning/language/tools/eval_base_model.py) in a visible window
# that closes itself; output under third_party\ai_agent_debugging\logs, the marker written in finally (2026-10-21).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\lm-eval-watched.ps1 -Models "7b,3b" -Split test
param([string]$Models = '7b', [string]$Split = 'test')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$LogDir = "$Root\third_party\ai_agent_debugging\logs"
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Log = "$LogDir\lm-eval-$stamp.log"
$Mark = "$LogDir\lm-eval.done"
$host.UI.RawUI.WindowTitle = "NEXA language baseline: $Models on $Split"
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$codes = @()
try {
  Set-Location -LiteralPath $Root
  foreach ($m in ($Models -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })) {
    Add-Content -LiteralPath $Log -Value "model $m split $Split $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
    & 'C:\Python313\python.exe' "$Root\machine-learning\language\tools\eval_base_model.py" --model $m --split $Split 2>&1 | ForEach-Object { Write-Host $_; Add-Content -LiteralPath $Log -Value $_ -Encoding utf8 }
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
