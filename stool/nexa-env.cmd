@echo off
rem ============================================================
rem  NEXA - THE DRIVE BOUNDARY, IN ONE PLACE
rem ============================================================
rem  Owner instruction, standing: "don't use c-drive, use the
rem  current dir only for any purpose" (repeated 2026-09-03 and
rem  2026-09-05). Checkpoint R0 requires the boundary to be
rem  RESOLVED - not assumed - before any further build.
rem
rem  Why this file exists at all: the boundary used to live only
rem  inside nexa-stool.cmd, so anything that invoked the engine
rem  directly (a build, a headless test run) silently wrote its
rem  caches to C:. That is exactly what happened on 2026-09-03/04
rem  and it is recorded as a violation in the R0 record. A policy
rem  that depends on remembering to use one entry point is not a
rem  boundary. Every entry point now calls THIS file first.
rem
rem  What it moves onto this drive:
rem    - the local derived-data cache
rem    - the Zen cache service's data directory
rem    - every temporary file the toolchain makes (TMP/TEMP)
rem    - UnrealBuildTool's own working directory
rem
rem  What it CANNOT move, and why - stated here so no run claims
rem  more than it did:
rem    - the engine installation itself (on E:, by the owner's own
rem      install choice);
rem    - the Zen service BINARIES under %LOCALAPPDATA%\UnrealEngine\
rem      Common\Zen\Install, which the engine installer put there
rem      and which it re-extracts on demand;
rem    - C:\ProgramData\Epic\UnrealBuildAccelerator (the build
rem      accelerator's machine-wide content store);
rem    - Windows' own temp/registry/service state.
rem  Moving those means changing a machine-wide engine
rem  installation. That is not a project decision and is NOT done
rem  without the owner saying so.
rem ============================================================

set "NEXA_DRIVE_ROOT=%~dp0"
set "NEXA_RUNTMP=%NEXA_DRIVE_ROOT%.run-tmp"

if not exist "%NEXA_RUNTMP%" mkdir "%NEXA_RUNTMP%" >nul 2>&1
if not exist "%NEXA_RUNTMP%\DDC" mkdir "%NEXA_RUNTMP%\DDC" >nul 2>&1
if not exist "%NEXA_RUNTMP%\Zen" mkdir "%NEXA_RUNTMP%\Zen" >nul 2>&1
if not exist "%NEXA_RUNTMP%\tmp" mkdir "%NEXA_RUNTMP%\tmp" >nul 2>&1
if not exist "%NEXA_RUNTMP%\UnrealBuildTool" mkdir "%NEXA_RUNTMP%\UnrealBuildTool" >nul 2>&1

rem the engine reads this exact variable name for the local DDC:
rem BaseEngine.ini [Zen.AutoLaunch] LocalDataCachePathEnvOverride
set "UE-LocalDataCachePath=%NEXA_RUNTMP%\DDC"
set "UE-SharedDataCachePath=None"

rem the toolchain's scratch space
set "TMP=%NEXA_RUNTMP%\tmp"
set "TEMP=%NEXA_RUNTMP%\tmp"
set "UBT_WORKING_DIR=%NEXA_RUNTMP%\UnrealBuildTool"

exit /b 0
