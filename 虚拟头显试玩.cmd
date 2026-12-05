@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\StartVirtualHeadset.ps1" %*
if errorlevel 1 pause

