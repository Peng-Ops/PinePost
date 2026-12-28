@echo off
setlocal
cd /d "%~dp0"
if not exist "play\PinePost.exe" (
  echo Please run build.ps1 or extract the complete Windows release.
  pause
  exit /b 1
)
start "" "%~dp0play\PinePost.exe"
