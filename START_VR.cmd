@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\StartHeadset.ps1" %*
if errorlevel 1 pause
