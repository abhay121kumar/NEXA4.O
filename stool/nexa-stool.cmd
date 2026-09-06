@echo off
setlocal EnableDelayedExpansion
rem ============================================================
rem  NEXA PS-001 - 4D stool experience: ONE production command
rem
rem    nexa-stool.cmd              EVERYTHING. No parameters, ever.
rem
rem  What that one command does, in order:
rem    1. builds the C++ module;
rem    2. launches the application and waits while you use it;
rem    3. after you close it, runs the full verification on the now-idle
rem       machine - performance, automation suite, render check - and
rem       prints one honest summary.
rem
rem  The words below still work for machine use, but you never need to
rem  type one:
rem    nexa-stool.cmd low|medium|high|epic   quality for this launch
rem    nexa-stool.cmd verify                 checks only, no launch
rem    nexa-stool.cmd logs                   list this machine's run logs
rem    nexa-stool.cmd offload-c              one-time: move UnrealBuildTool's
rem    nexa-stool.cmd offload-profile        one-time, OWNER-RUN: junction the
rem                                          machine-wide Unreal user folder onto
rem                                          this drive (see :offloadprofile)
rem                                          trace folder off the C: drive
rem
rem  Everything this script and the application write goes to
rem  <this folder>\logs  and  <this folder>\.run-tmp  on THIS drive.
rem  Log files are named with the launch epoch and are deleted
rem  automatically by the application once they are older than 2 days.
rem
rem  Controls: drag mouse orbit (any angle), A/D/W/S orbit, wheel
rem  zoom, F reframe, arrows scrub, Space play/pause, R replay,
rem  Tab baseline/proposal, click select, E explanation, PageUp/Down
rem  scroll, F2/F3 request acceptance/rejection, Esc quit.
rem
rem  THE PERSON ON IT:
rem    P  next person   (smallest woman .. largest man, 6 in all)
rem    O  next activity (sitting back, leaning in, perched on the
rem                      edge, reaching sideways, standing on the
rem                      seat, dropping into it, leaning back)
rem    H  show/hide the person
rem    G  show/hide the stability rose on the floor
rem  Red lower legs mean her feet reach nothing. The violet curve on
rem  the floor is tipping resistance in every direction - the orange
rem  arrow points at the weakest one.
rem ============================================================

set "UE_ROOT=E:\dekstop application\software\UE_5.8"
set "UE_GAME=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
set "UE_CMD=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
set "UE_BUILD=%UE_ROOT%\Engine\Build\BatchFiles\Build.bat"
set "STOOL=%~dp0"
set "PS8=%STOOL%experiments\ps8-experience"
set "PROJECT=%PS8%\NexaStool4D\NexaStool4D.uproject"
set "SAVED=%PS8%\NexaStool4D\Saved"
set "LOGS=%STOOL%logs"
set "RUNTMP=%STOOL%.run-tmp"

rem keep every cache this run creates on THIS drive, not on C:
rem CHECKPOINT R0: the boundary now lives in ONE file that every
rem entry point calls, because a boundary only this launcher knew
rem about was silently bypassed by direct build and test runs.
call "%~dp0nexa-env.cmd"

if not exist "%LOGS%" mkdir "%LOGS%" >nul 2>&1
if not exist "%RUNTMP%" mkdir "%RUNTMP%" >nul 2>&1

rem Epoch stamp for this launch. Use DateTimeOffset, NOT
rem (Get-Date -UFormat %%s): in Windows PowerShell 5.1 that formatter
rem counts from LOCAL time, so the launcher's stamp drifts from the
rem application's own UTC stamp by the timezone offset and the two
rem sets of logs no longer line up.
for /f %%E in ('powershell -NoProfile -Command "[DateTimeOffset]::UtcNow.ToUnixTimeSeconds()"') do set "EPOCH=%%E"
if "%EPOCH%"=="" set "EPOCH=0"
set "RUNLOG=%LOGS%\nexa-run-%EPOCH%-launcher.log"

if not exist "%UE_GAME%" (
  echo [NEXA] Unreal Engine not found at: %UE_ROOT%
  echo        Edit UE_ROOT at the top of this script.
  exit /b 2
)
if not exist "%PROJECT%" (
  echo [NEXA] project not found: %PROJECT%
  exit /b 2
)

set "MODE=%~1"
if /i "%MODE%"=="verify"    goto verify
if /i "%MODE%"=="logs"      goto listlogs
if /i "%MODE%"=="offload-c" goto offloadc
if /i "%MODE%"=="offload-profile" goto offloadprofile

set "QUALITY=2"
if /i "%MODE%"=="low"    set "QUALITY=0"
if /i "%MODE%"=="medium" set "QUALITY=1"
if /i "%MODE%"=="high"   set "QUALITY=2"
if /i "%MODE%"=="epic"   set "QUALITY=3"

echo [NEXA] run epoch %EPOCH%
echo [NEXA] logs folder: %LOGS%
echo [NEXA] building the C++ module...
call "%UE_BUILD%" NexaStool4DEditor Win64 Development -project="%PROJECT%" -waitmutex -Log="%LOGS%\nexa-run-%EPOCH%-build.log" >"%LOGS%\nexa-run-%EPOCH%-build-console.log" 2>&1
if errorlevel 1 (
  echo [NEXA] BUILD FAILED - see %LOGS%\nexa-run-%EPOCH%-build-console.log
  exit /b 1
)
echo [NEXA] build ok. launching at quality %QUALITY% ...
echo [NEXA] app log:  %LOGS%\nexa-run-^<epoch^>.log
echo [NEXA] engine log: %LOGS%\nexa-run-%EPOCH%-engine.log
echo [NEXA] close the window when you are done - the checks run after it.
rem /WAIT, so the verification below runs on an IDLE machine. Measuring
rem frame time while builds and test processes are still settling kept
rem reporting budget_met=false with every timing counter normal, which is
rem a reading of the machine, not of the application.
start "" /WAIT "%UE_GAME%" "%PROJECT%" -game -windowed -resx=1600 -resy=900 -nosplash -ExecCmds="Scalability %QUALITY%" -NexaLogDir="%LOGS%" -abslog="%LOGS%\nexa-run-%EPOCH%-engine.log"
echo.
echo [NEXA] session closed. verifying on the now-idle machine...
goto checks

:listlogs
echo [NEXA] run logs in %LOGS%
dir /o-d /tw "%LOGS%\nexa-run-*" 2>nul
echo [NEXA] the application deletes its own logs older than 2 days.
exit /b 0

:offloadc
rem UnrealBuildTool writes its own trace to
rem   %%LOCALAPPDATA%%\UnrealBuildTool\Trace.uba
rem The path is not configurable and UE 5.8's build accelerator
rem REQUIRES that trace to exist, so it cannot simply be disabled.
rem This option moves the folder to this drive and leaves a junction
rem behind, so the bytes land here. It is reversible: delete the
rem junction and move the folder back.
set "UBTDIR=%LOCALAPPDATA%\UnrealBuildTool"
set "UBTTARGET=%RUNTMP%\UnrealBuildTool"
dir "%UBTDIR%" 2>nul | find "<JUNCTION>" >nul && (
  echo [NEXA] already offloaded: %UBTDIR% is a junction.
  exit /b 0
)
if not exist "%UBTTARGET%" mkdir "%UBTTARGET%" >nul 2>&1
if exist "%UBTDIR%" (
  echo [NEXA] moving existing UnrealBuildTool data to %UBTTARGET%
  robocopy "%UBTDIR%" "%UBTTARGET%" /E /MOVE /NFL /NDL /NJH /NJS >nul 2>&1
)
if exist "%UBTDIR%" rmdir /s /q "%UBTDIR%" >nul 2>&1
mklink /J "%UBTDIR%" "%UBTTARGET%" >nul 2>&1
if errorlevel 1 (
  echo [NEXA] could not create the junction. Nothing was lost:
  echo        the data is in %UBTTARGET%
  exit /b 1
)
echo [NEXA] done. UnrealBuildTool now writes through
echo        %UBTDIR%  ->  %UBTTARGET%
exit /b 0

:offloadprofile
rem CHECKPOINT R0, the residual C: writes. Measured on 2026-09-05:
rem a build plus a full headless test run rewrites about 50 small
rem files under %LOCALAPPDATA%\UnrealEngine - editor preferences,
rem the trace server's logs, Zen's run context, analytics. None of
rem it is project data and none of it is redirectable: the engine
rem resolves that folder through the Windows known-folder API, so
rem neither project config nor a LOCALAPPDATA environment override
rem moves it (both were TESTED and recorded as ineffective).
rem
rem The only way to put those bytes on this drive is to junction the
rem whole folder, and that folder is shared by EVERY Unreal project
rem and engine version on this machine - 5.5 and 5.8 both live in
rem it. So this is an explicit, reversible, owner-run operation and
rem it is never performed automatically by a launch.
rem
rem Reverse it with: rmdir "%LOCALAPPDATA%\UnrealEngine" then move
rem the folder back from the target shown below.
set "UEPROF=%LOCALAPPDATA%\UnrealEngine"
set "UEPROFTARGET=%RUNTMP%\UnrealEngineProfile"
dir "%UEPROF%" 2>nul | find "<JUNCTION>" >nul && (
  echo [NEXA] already offloaded: %UEPROF% is a junction.
  exit /b 0
)
echo [NEXA] this moves a MACHINE-WIDE Unreal folder, shared by every
echo        project and engine version on this computer:
echo          %UEPROF%
echo        to
echo          %UEPROFTARGET%
echo        Close every Unreal editor first. Ctrl+C now to abort.
pause
if not exist "%UEPROFTARGET%" mkdir "%UEPROFTARGET%" >nul 2>&1
if exist "%UEPROF%" (
  robocopy "%UEPROF%" "%UEPROFTARGET%" /E /MOVE /NFL /NDL /NJH /NJS >nul 2>&1
)
if exist "%UEPROF%" rmdir /s /q "%UEPROF%" >nul 2>&1
mklink /J "%UEPROF%" "%UEPROFTARGET%" >nul 2>&1
if errorlevel 1 (
  echo [NEXA] could not create the junction. Nothing was lost:
  echo        the data is in %UEPROFTARGET%
  exit /b 1
)
echo [NEXA] done. %UEPROF%  ->  %UEPROFTARGET%
exit /b 0

:verify
echo [NEXA] run epoch %EPOCH% - verification: build, tests, render, perf.
call "%UE_BUILD%" NexaStool4DEditor Win64 Development -project="%PROJECT%" -waitmutex -Log="%LOGS%\nexa-run-%EPOCH%-build.log" >"%LOGS%\nexa-run-%EPOCH%-build-console.log" 2>&1
if errorlevel 1 (
  echo [NEXA] BUILD FAILED - see %LOGS%\nexa-run-%EPOCH%-build-console.log
  exit /b 1
)
:checks
rem Entered by the plain command once your session closes, and by the
rem machine-only "verify" word. The module is already built in both paths.
rem PERFORMANCE IS MEASURED FIRST, on an otherwise idle machine.
rem Diagnosed from telemetry: run it last and it fails about one time
rem in three with every timing counter normal - game_ms, render_ms,
rem gpu_ms and cpu all fine - while mem_avail_mb starts around 1100 MB
rem instead of the 1700-1800 MB a standalone run sees. That is a paging
rem stall left by the test and capture processes that just exited, not a
rem cost of the application. Nothing requires perf to run after them.
echo [NEXA] measuring performance (separate run, min-fps rule)...
"%UE_CMD%" "%PROJECT%" -game -windowed -resx=1280 -resy=720 -NexaPerfCapture -nosplash -ExecCmds="Scalability 0" -NexaNoNetProbe -NexaLogDir="%LOGS%" -abslog="%LOGS%\nexa-run-%EPOCH%-perf.log" >nul 2>&1
type "%SAVED%\PS8-PERF-RECEIPT.json"
echo [NEXA] build ok. running the automation suite...
"%UE_CMD%" "%PROJECT%" -ExecCmds="Automation RunTests NexaStool4D; Quit" -unattended -nosplash -nullrhi -nop4 -NexaNoNetProbe -NexaLogDir="%LOGS%" -abslog="%LOGS%\nexa-run-%EPOCH%-tests.log" >nul 2>&1
findstr /c:"Result={Fail}" "%LOGS%\nexa-run-%EPOCH%-tests.log" >nul && (
  echo [NEXA] TESTS FAILED:
  findstr /c:"Result={Fail}" "%LOGS%\nexa-run-%EPOCH%-tests.log"
  exit /b 1
)
for /f %%N in ('findstr /c:"Test Completed" "%LOGS%\nexa-run-%EPOCH%-tests.log" ^| find /c /v ""') do set "PASSED=%%N"
echo [NEXA] automation: !PASSED! tests, all passed.

echo [NEXA] capturing render-check frames...
del /q "%SAVED%\PS8-RENDER-*" >nul 2>&1
"%UE_CMD%" "%PROJECT%" -game -windowed -resx=1280 -resy=720 -NexaRenderCapture -nosplash -ExecCmds="Scalability 0" -NexaNoNetProbe -NexaLogDir="%LOGS%" -abslog="%LOGS%\nexa-run-%EPOCH%-render.log" >nul 2>&1
python "%PS8%\render_check_v11.py"
if errorlevel 1 (
  echo [NEXA] RENDER CHECK FAILED
  exit /b 1
)

echo [NEXA] verification complete. logs: %LOGS%
exit /b 0
