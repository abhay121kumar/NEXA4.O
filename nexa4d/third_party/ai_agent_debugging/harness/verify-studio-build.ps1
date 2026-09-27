# Build NEXA Studio ONLY (no launch), to prove the owner's run-nexa.cmd still compiles after this week's changes.
# Same command, same target, same output locations as tools/build/run-nexa.ps1 - it simply does not start the app.
$ErrorActionPreference = 'Continue'
$Root = 'D:\personal project\NEXA-4\nexa4d'
$UE   = 'E:\dekstop application\software\UE_5.8'
$Proj = "$Root\frontend\studio\NexaStudio.uproject"
$Out  = "$Root\builds\ue"
$Mark = "$Root\third_party\ai_agent_debugging\logs\build\studio-build.done"
$Log  = "$Root\third_party\ai_agent_debugging\logs\build\studio-build.log"
$host.UI.RawUI.WindowTitle = 'NEXA Studio build check (no launch)'
if (Test-Path $Mark) { Remove-Item $Mark -Force }
foreach ($d in @("$Out\DDC", "$Out\Zen\Data", "$Out\tmp", "$Out\UBT", "$Out\UBA", "$Root\third_party\ai_agent_debugging\logs\build")) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$Out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$Out\tmp"; $env:TEMP = $env:TMP; $env:UBT_WORKING_DIR = "$Out\UBT"
$env:LOCALAPPDATA = "$Out\profile\LocalAppData"; $env:APPDATA = "$Out\profile\AppData"
$stamp = (Get-Date).ToString('yyyyMMdd-HHmmss')
Set-Content -Path $Log -Value "NEXA Studio build check $stamp" -Encoding utf8
Write-Host "Building NexaStudioEditor (this is the same build run-nexa.cmd does). No app will be started."
& "$UE\Engine\Build\BatchFiles\Build.bat" NexaStudioEditor Win64 Development -Project="$Proj" -WaitMutex -NoHotReload -Log="$Root\third_party\ai_agent_debugging\logs\build\studio-build-check-$stamp.log" 2>&1 |
  ForEach-Object { Write-Host $_; Add-Content -Path $Log -Value $_ -Encoding utf8 }
$code = $LASTEXITCODE
Add-Content -Path $Log -Value "BUILD EXIT $code" -Encoding utf8
Set-Content -Path $Mark -Value "exit=$code  $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -Encoding utf8
if ($code -eq 0) { Write-Host "`n==== STUDIO BUILD OK: run-nexa.cmd is not broken ====" -ForegroundColor Green }
else { Write-Host "`n==== STUDIO BUILD FAILED (exit $code) ====" -ForegroundColor Red }
