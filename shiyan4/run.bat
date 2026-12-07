@echo off
setlocal
cd /d "%~dp0"

start "" "%~dp0shiyan4\build\release\shiyan4.exe"
ping -n 3 127.0.0.1 >nul
start "" "%~dp0DeviceSimulator\build\release\DeviceSimulator.exe" --auto

endlocal
