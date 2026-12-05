@echo off
setlocal
start "" "%~dp0Windows\TidePost.exe" -vr -d3d11 -windowed -ResX=1440 -ResY=810 %*

