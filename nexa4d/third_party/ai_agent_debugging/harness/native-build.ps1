# Build and run the native suite in a visible window that closes itself, logging under <repo>\logs\build only.
# The window is gone when it ends, so the log and the marker below are the whole record.
#
# 2026-09-26: the build script runs as a SEPARATE PROCESS and the marker is written in a finally block, so a failed
# ctest can no longer end this script before the marker exists (a watcher then waited forever).
# 2026-09-27: one log folder (owner rule): everything here goes under logs\build.
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$LogDir = "$Root\third_party\ai_agent_debugging\logs\build"
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$Log  = "$LogDir\native-build.log"
$Mark = "$LogDir\native-build.done"
$host.UI.RawUI.WindowTitle = 'NEXA native build + tests'
if (Test-Path $Mark) { Remove-Item $Mark -Force }
$env:PATH = 'D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit\bin;' + $env:PATH
$env:CMAKE_BUILD_PARALLEL_LEVEL = '6'   # 15 parallel header-heavy compiles exhausted 16 GB and killed a compiler with no diagnostic
$env:TMP = "$Root\builds\ue\tmp"
$env:TEMP = $env:TMP
$code = -1
try {
  Set-Content -Path $Log -Value "native build $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
  $script = "$Root\devops\build\configure-and-build.ps1"
  $p = Start-Process powershell -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File',"`"$script`"" -Wait -PassThru -NoNewWindow -RedirectStandardOutput "$Log.out" -RedirectStandardError "$Log.err"
  $code = $p.ExitCode
  if (Test-Path "$Log.out") { Get-Content "$Log.out" | Add-Content -Path $Log -Encoding utf8 }
  if (Test-Path "$Log.err") { Get-Content "$Log.err" | Add-Content -Path $Log -Encoding utf8 }
} catch {
  Add-Content -Path $Log -Value "HARNESS ERROR: $_" -Encoding utf8
} finally {
  Add-Content -Path $Log -Value "EXIT $code" -Encoding utf8
  Set-Content -Path $Mark -Value "exit=$code  $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
}
