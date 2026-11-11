# Agent harness: a syntax-only compile (g++ -fsyntax-only) of a few sources with the native build's include paths, so a
# slip in a header is found in a minute instead of after a 30-minute rebuild (2026-10-22). Output to the log; exit 0 when
# every file compiles.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\syntax-check.ps1 -Files "qa/tests/unit/x.cpp,backend/cli/nexa_cli.cpp"
param([string]$Files = 'backend/cli/nexa_cli.cpp')
$ErrorActionPreference = 'Continue'
$N4 = 'D:\personal project\NEXA-4\nexa4d'
$DK = 'D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit\bin'
$env:PATH = "$DK;" + $env:PATH
$env:TMP = "$N4\builds\ue\tmp"; $env:TEMP = $env:TMP
$Dir = Join-Path $N4 'third_party\ai_agent_debugging\logs\build'
$Log = Join-Path $Dir "syntax-$(Get-Date -Format 'yyyyMMdd-HHmmss').log"
$libs = 'application','foundation','intent','knowledge','planning','world','learning','creation','transactions','constraints','behaviour','revision','dialogue','models','runtime','interaction'
$inc = @()
foreach ($l in $libs) { $p = "$N4/backend/libs/$l/include"; if (Test-Path -LiteralPath $p) { $inc += "-I`"$p`"" } }
$inc += "-I`"$N4/third_party`""
$inc += "-I`"$N4/machine-learning/models/include`""
$failed = 0
$procs = @()
foreach ($f in ($Files -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })) {
  $out = "$Log.$([IO.Path]::GetFileNameWithoutExtension($f)).txt"
  # -Wshadow (2026-10-30, mistakes 27, 111 and 113): a name hiding another - in the same function (C4456), a parameter
  # (C4457) or a class member (C4458) - is an error in the Studio's compiler and passed this check silently three times;
  # the lines it finds are listed in the log below
  $gccArgs = @('-std=c++20', '-fsyntax-only', '-Wall', '-Wextra', '-Wshadow') + $inc + @("`"$N4/$f`"")
  $p = Start-Process "$DK\g++.exe" -ArgumentList $gccArgs -PassThru -NoNewWindow -RedirectStandardOutput "$out.out" -RedirectStandardError $out
  $null = $p.Handle   # opened at once, so the exit code is still readable after the process ends
  $procs += [pscustomobject]@{ File = $f; Out = $out; P = $p }
}
foreach ($x in $procs) {
  $x.P.WaitForExit()
  $errs = @(Get-Content -LiteralPath $x.Out -ErrorAction SilentlyContinue | Where-Object { $_ -match 'error:' })
  $shadows = @(Get-Content -LiteralPath $x.Out -ErrorAction SilentlyContinue | Where-Object { $_ -match 'Wshadow' } | Select-Object -Unique)
  if ($x.P.ExitCode -ne 0) { $failed++ }
  Add-Content -LiteralPath $Log -Value "$($x.File) exit=$($x.P.ExitCode) errors=$($errs.Count) shadowing=$($shadows.Count)" -Encoding utf8
  $errs | Select-Object -First 5 | ForEach-Object { Add-Content -LiteralPath $Log -Value "  $_" -Encoding utf8 }
  $shadows | Select-Object -First 20 | ForEach-Object { Add-Content -LiteralPath $Log -Value "  SHADOW $_" -Encoding utf8 }
}
Add-Content -LiteralPath $Log -Value "SYNTAX $(if ($failed -eq 0) { 'PASSED' } else { "FAILED $failed" })" -Encoding utf8
Write-Output $Log
exit $failed
