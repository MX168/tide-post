@echo off
setlocal
if exist "%~dp0Windows\TidePost.exe" (
    start "" "%~dp0Windows\TidePost.exe" -d3d11 -nohmd -windowed -ResX=1440 -ResY=810 %*
    exit /b
)
set "TIDE_PROJECT=%~dp0TidePost.uproject"
powershell -NoProfile -Command "$inst=(Get-Content -Raw -LiteralPath (Join-Path $env:ProgramData 'Epic/UnrealEngineLauncher/LauncherInstalled.dat') | ConvertFrom-Json).InstallationList | Where-Object AppName -eq 'UE_5.9' | Select-Object -First 1; if(-not $inst){Write-Host 'UE 5.9 was not found.'; exit 1}; $bin=Join-Path $inst.InstallLocation 'Engine/Binaries/Win64/UnrealEditor.exe'; & $bin $env:TIDE_PROJECT '-game' '-d3d11' '-nohmd' '-windowed' '-ResX=1440' '-ResY=810' %*"
if errorlevel 1 pause

