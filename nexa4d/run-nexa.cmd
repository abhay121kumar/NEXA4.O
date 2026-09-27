@echo off
rem The one command: rebuild NEXA Studio from the current source, then run it.
rem   run-nexa.cmd            rebuild (incremental) and run
rem   run-nexa.cmd -NoBuild   run only
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0devops\build\run-nexa.ps1" %*
