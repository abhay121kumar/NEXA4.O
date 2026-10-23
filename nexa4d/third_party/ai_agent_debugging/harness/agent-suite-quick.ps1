# Agent harness (2026-10-23): compile ONE learning-agent test file straight with g++ (the learning library is
# header-only standard C++ and needs only its own headers and the test harness) and run it. For iterating on steps A1 to
# A6 between full builds; the chain still builds and runs them through CMake. Output to the console; exit = the test's.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File third_party\ai_agent_debugging\harness\agent-suite-quick.ps1 -Test agent_environment_tests
param([string]$Test = 'agent_environment_tests', [string]$Opt = '-O2')
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$DK = 'D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit\bin'
$Out = "$Root\third_party\ai_agent_debugging\scratch\agent-quick"
New-Item -ItemType Directory -Force -Path $Out, "$Root\builds\tmp" | Out-Null
$env:PATH = "$DK;" + $env:PATH
$env:TMP = "$Root\builds\tmp"; $env:TEMP = $env:TMP
$src = "$Root\qa\tests\unit\$Test.cpp"
$exe = "$Out\$Test.exe"
$t0 = Get-Date
& "$DK\g++.exe" $Opt -std=c++20 -Wall -Wextra -Wpedantic "-I$Root\backend\libs\learning\include" "-I$Root\backend\libs\foundation\include" "-I$Root\third_party" $src -o $exe 2>&1 | Select-Object -First 40
if ($LASTEXITCODE -ne 0) { "COMPILE FAILED ($Test)"; exit 2 }
"compiled $Test in $([int]((Get-Date) - $t0).TotalSeconds) s"
& $exe "$Out\$Test-result.json"
$code = $LASTEXITCODE
"exit=$code"
exit $code
