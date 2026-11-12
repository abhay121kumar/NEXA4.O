# Agent harness (N10 step 1, 2026-10-19): llama-bench on the 7B at 6, 8, 10 and 12 threads, prompt 256 / answer 64 tokens,
# in a visible window that closes itself. The record goes to evidence/n10; the marker is written in finally. The owner's
# PC must be otherwise idle while it runs (the numbers are the point).
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$Bench = Join-Path $N4 'machine-learning\toolchain\llama.cpp\llama-bench.exe'
$Model = Join-Path $N4 'machine-learning\toolchain\models\qwen2.5-7b-instruct-q4_k_m.gguf'
$Dir = Join-Path $N4 'third_party\ai_agent_debugging\evidence\n10'
New-Item -ItemType Directory -Force -Path $Dir | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$Out = Join-Path $Dir "thread-bench-$stamp.md"
$Mark = Join-Path $N4 'third_party\ai_agent_debugging\logs\harness\thread-bench.done'
if (Test-Path -LiteralPath $Mark) { Remove-Item -LiteralPath $Mark -Force }
$host.UI.RawUI.WindowTitle = 'NEXA model thread bench (agent)'
$env:TMP = "$N4\builds\ue\tmp"; $env:TEMP = $env:TMP
$exit = -1
try {
  $cpu = (Get-CimInstance Win32_Processor | Select-Object -First 1).Name
  @("# llama-bench, qwen2.5-7b-instruct-q4_k_m, $stamp", '', "CPU: $cpu; threads 6, 8, 10, 12; prompt 256 tokens, answer 64 tokens, 3 repetitions each.", '') | Set-Content -LiteralPath $Out -Encoding utf8
  $p = Start-Process -FilePath $Bench -ArgumentList @('-m', "`"$Model`"", '-t', '6,8,10,12', '-p', '256', '-n', '64', '-r', '3', '-o', 'md') -PassThru -NoNewWindow -RedirectStandardOutput "$Out.out" -RedirectStandardError "$Out.err"
  $null = $p.Handle
  $p.WaitForExit()
  $exit = $p.ExitCode
  Get-Content -LiteralPath "$Out.out" -Encoding UTF8 | Add-Content -LiteralPath $Out -Encoding utf8
  if (Test-Path "$Out.err") { $fence = [string][char]96 * 3; ('' , ($fence + 'text'), (Get-Content -LiteralPath "$Out.err" -Raw), $fence) | Add-Content -LiteralPath $Out -Encoding utf8 }
} finally {
  Set-Content -LiteralPath $Mark -Value "exit=$exit record=$Out" -Encoding utf8
}
