# The one command: rebuild NEXA Studio from the current source, then run it. No cook, no package, no installer.
#
# Every run compiles whatever changed (Unreal's build tool is incremental: seconds when nothing changed, a few minutes
# after a large change) and then starts the application from the built editor binaries as a game window. If the build
# fails, the errors are printed and nothing is started. Everything Unreal writes goes under builds/ue on D:.
#
#   run-nexa.cmd                  (from the nexa4d folder; the .cmd calls this file)
#   run-nexa.cmd -NoBuild         run without rebuilding (only when nothing changed)
param([switch]$NoBuild)
$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out = "$Root\builds\ue"
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\UBT", "$Out\UBA", "$Root\logs\build", "$Root\logs\app", "$Out\profile\LocalAppData", "$Out\profile\AppData")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = "$Out\tmp"; $env:UBT_WORKING_DIR = "$Out\UBT"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$stamp = (Get-Date).ToString('yyyyMMdd-HHmmss')
$host.UI.RawUI.WindowTitle = 'NEXA: rebuild, then run'

if (-not $NoBuild) {
  Write-Host ''
  Write-Host "==== 1/2  Rebuilding NEXA Studio from the current source ($(Get-Date -Format 'HH:mm:ss')) ====" -ForegroundColor Cyan
  $t0 = Get-Date
  & "$UE\Engine\Build\BatchFiles\Build.bat" NexaStudioEditor Win64 Development -Project="$Proj" -WaitMutex -NoHotReload -Log="$Root\logs\build\run-nexa-build-$stamp.log" -UBATraceOutputFile="$Out\UBA\run-nexa-$stamp.uba" 2>&1 |
    ForEach-Object { $line = "$_"; if ($line -match 'error|Error|ERROR') { Write-Host $line -ForegroundColor Red } elseif ($line -match 'Compiling|Linking|Building|Total execution time|Result:') { Write-Host $line } }
  $exit = $LASTEXITCODE
  $secs = [int]((Get-Date) - $t0).TotalSeconds
  if ($exit -ne 0) {
    Write-Host ''; Write-Host "==== BUILD FAILED (exit $exit, $secs s). Nothing started. Log: $Root\logs\build\run-nexa-build-$stamp.log ====" -ForegroundColor Red
    exit $exit
  }
  Write-Host "==== build ok in $secs s ====" -ForegroundColor Green
}

Write-Host ''
Write-Host "==== 2/2  Starting NEXA Studio ($(Get-Date -Format 'HH:mm:ss')) - close its window to end ====" -ForegroundColor Cyan
Write-Host "     application log: $Root\logs\app\run-nexa-app-$stamp.log"
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Proj" -game -windowed -resx=1600 -resy=900 -nosplash -abslog="$Root\logs\app\run-nexa-app-$stamp.log"
Write-Host "==== NEXA Studio closed ($(Get-Date -Format 'HH:mm:ss')) ====" -ForegroundColor Cyan
