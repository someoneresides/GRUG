@echo off
setlocal
set "APP=%~dp0..\dist\GRUG Chat\GRUG Chat.exe"
if not exist "%APP%" (
  echo GRUG Chat is not built yet. See DESKTOP_APP.md for build steps.
  exit /b 1
)
start "GRUG Chat" "%APP%"
