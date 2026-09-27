# Build a runnable, unsigned Windows package of NEXA Studio, under builds/ on D:.
#
# Uses Unreal's own automation tool to build, cook and stage the application, then lays a small installer around it:
# install.cmd copies to a chosen directory and writes a Start menu shortcut, uninstall.cmd removes it, and
# release.json carries the version, the file list and a SHA-256 per file so an updater can tell what changed.
# Signing needs a certificate, which this script does not have; the package it makes is unsigned and says so.
param(
  [string]$Root = 'D:\personal project\NEXA-4\nexa4d',
  [string]$UE = 'E:\dekstop application\software\UE_5.8',
  [string]$Version = '0.12.0',
  [switch]$SkipCook
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$proj = Join-Path $Root 'apps\studio\NexaStudio.uproject'
$out = Join-Path $Root 'builds\ue'
$dist = Join-Path $Root 'builds\windows-x64\distribution'
$archive = Join-Path $dist "NexaStudio-$Version"
foreach ($d in @("$out\DDC", "$out\Zen\Data", "$out\tmp", "$out\UBT", "$Root\logs\build", $dist)) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
${env:UE-LocalDataCachePath} = "$out\DDC"; ${env:UE-SharedDataCachePath} = 'None'
$env:TMP = "$out\tmp"; $env:TEMP = "$out\tmp"; $env:UBT_WORKING_DIR = "$out\UBT"
$stamp = (Get-Date).ToUniversalTime().ToString('yyyyMMdd-HHmmss')
$report = [ordered]@{ run_utc = (Get-Date).ToUniversalTime().ToString('o'); version = $Version; archive = $archive; signed = $false }

# A cook needs room: it grows apps/studio/Intermediate to about 5 GB before the 966 MB package appears. Twice this
# drive filled part-way through and Unreal's store failed with "Failed to establish oplog on the ZenServer", which
# reads like a server fault and is really a full disk. So the room is checked first, and what to clear is named.
if (-not $SkipCook) {
  $freeGB = [math]::Round((Get-PSDrive D).Free / 1GB, 2)
  if ($freeGB -lt 6.0) {
    "not enough room to cook: $freeGB GB free on D, and a cook needs about 6 GB."
    "clear these (all of it comes back on its own) and run this again:"
    foreach ($p in @("$Root\apps\studio\Intermediate", "$Root\apps\studio\Saved")) {
      if (Test-Path $p) {
        $mb = [math]::Round(((Get-ChildItem $p -Recurse -File -Force -ErrorAction SilentlyContinue | Measure-Object Length -Sum).Sum) / 1MB)
        "  Remove-Item -LiteralPath '$p' -Recurse -Force     # $mb MB"
      }
    }
    "  Clear-RecycleBin -DriveLetter D -Force"
    exit 1
  }
  "package: build, cook and stage NexaStudio Win64 Development (unsigned) - $freeGB GB free on D"
  & "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="$proj" -platform=Win64 -clientconfig=Development `
      -build -cook -stage -pak -archive -archivedirectory="$archive" -nop4 -utf8output -unattended `
      -nocompileeditor -skipbuildeditor -CrashReporter=false 2>&1 | Tee-Object -FilePath "$Root\logs\build\package-$stamp.log" | Select-String 'BUILD SUCCESSFUL|BUILD FAILED|Error:|error ' | Select-Object -First 12
  $report.uat_exit = $LASTEXITCODE
  if ($LASTEXITCODE -ne 0) { "PACKAGING FAILED exit=$LASTEXITCODE (log $Root\logs\build\package-$stamp.log)"; exit $LASTEXITCODE }
}

# Some engine versions archive into a platform subfolder; fold it up so the package is one directory
foreach ($sub in @('Windows', 'WindowsClient', 'Win64')) {
  $staged = Join-Path $archive $sub
  if (Test-Path (Join-Path $staged 'NexaStudio.exe')) {
    foreach ($item in Get-ChildItem -LiteralPath $staged) { Move-Item -LiteralPath $item.FullName -Destination $archive -Force }
    break
  }
}
if (-not (Test-Path $archive)) { "no archived build found at $archive"; exit 1 }
$exe = Get-ChildItem -LiteralPath $archive -Filter 'NexaStudio.exe' -Recurse | Select-Object -First 1
if (-not $exe) { "no NexaStudio.exe in the archive"; exit 1 }
$report.executable = $exe.FullName.Substring($archive.Length + 1)

# ---- installer and uninstaller: plain, inspectable, no elevation needed
$install = @'
@echo off
setlocal
set "TARGET=%~1"
if "%TARGET%"=="" set "TARGET=%LOCALAPPDATA%\NEXA\Studio"
echo Installing NEXA Studio to "%TARGET%"
robocopy "%~dp0." "%TARGET%" /E /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 ( echo Copy failed. & exit /b 1 )
set "MENU=%APPDATA%\Microsoft\Windows\Start Menu\Programs"
powershell -NoProfile -Command "$s=(New-Object -ComObject WScript.Shell).CreateShortcut('%MENU%\NEXA Studio.lnk'); $s.TargetPath='%TARGET%\__EXE__'; $s.WorkingDirectory='%TARGET%'; $s.Save()"
echo Done. Start NEXA Studio from the Start menu, or run "%TARGET%\__EXE__".
endlocal
'@
$uninstall = @'
@echo off
setlocal
set "TARGET=%~1"
if "%TARGET%"=="" set "TARGET=%LOCALAPPDATA%\NEXA\Studio"
rem cmd reads this file line by line as it runs, and this file lives inside the directory being removed: deleting it
rem mid-run leaves cmd with nothing to read. So the first thing it does is copy itself out and run that copy.
if /I not "%~dp0"=="%TEMP%\" (
  copy /Y "%~f0" "%TEMP%\nexa-uninstall.cmd" >nul
  "%TEMP%\nexa-uninstall.cmd" "%TARGET%"
  exit /b %ERRORLEVEL%
)
cd /d "%TEMP%"
echo Closing NEXA Studio if it is running
taskkill /IM NexaStudio.exe /F >nul 2>nul
rem the content files stay locked for a moment after the process goes
ping -n 4 127.0.0.1 >nul
echo Removing NEXA Studio from "%TARGET%"
del "%APPDATA%\Microsoft\Windows\Start Menu\Programs\NEXA Studio.lnk" >nul 2>nul
rmdir /S /Q "%TARGET%" >nul 2>nul
if exist "%TARGET%" (
  echo Some files could not be removed. Close NEXA Studio and run this again.
  exit /b 1
)
echo Done. NEXA Studio has been removed.
endlocal
'@
$install = $install.Replace('__EXE__', $report.executable)
$uninstall = $uninstall.Replace('__EXE__', $report.executable)
[System.IO.File]::WriteAllText((Join-Path $archive 'install.cmd'), $install, (New-Object System.Text.UTF8Encoding($false)))
[System.IO.File]::WriteAllText((Join-Path $archive 'uninstall.cmd'), $uninstall, (New-Object System.Text.UTF8Encoding($false)))

# ---- release manifest: what an updater compares
$files = @()
foreach ($f in Get-ChildItem -LiteralPath $archive -Recurse -File) {
  $files += [ordered]@{ path = ($f.FullName.Substring($archive.Length + 1) -replace '\\', '/'); bytes = $f.Length; sha256 = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash }
}
$manifest = [ordered]@{ product = 'NEXA Studio'; version = $Version; built_utc = $report.run_utc; signed = $false; executable = $report.executable; files = $files }
[System.IO.File]::WriteAllText((Join-Path $archive 'release.json'), (($manifest | ConvertTo-Json -Depth 5) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
$report.files = @($files).Count
$report.bytes = (@($files) | ForEach-Object { $_.bytes } | Measure-Object -Sum).Sum   # an ordered dictionary has no properties to measure
$report.install = 'install.cmd [target directory]'
$report.uninstall = 'uninstall.cmd [target directory]'
$path = Join-Path $Root "docs\results\PHASE11-PACKAGE-$stamp.json"
[System.IO.File]::WriteAllText($path, (($report | ConvertTo-Json -Depth 5) + "`n"), (New-Object System.Text.UTF8Encoding($false)))
"packaged $($report.files) files, $([math]::Round($report.bytes/1MB)) MB, executable $($report.executable)"
"results -> $path"
"D_free_GB: $([math]::Round((Get-PSDrive D).Free/1GB,2))"
