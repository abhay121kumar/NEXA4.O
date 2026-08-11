# Build q1_instrument with the vendored w64devkit toolchain (D-drive only).
# CRITICAL: w64devkit bin must be FIRST in PATH, or the ancient C:\MinGW
# assembler intercepts GCC's subprogram lookup and the build fails.
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$bin  = (Resolve-Path (Join-Path $root '..\..\tools\w64devkit\bin')).Path
$env:PATH = "$bin;$env:PATH"
cmake -G Ninja -B "$root\build" -S "$root" -DCMAKE_BUILD_TYPE=Release
if ($?) { cmake --build "$root\build" }
