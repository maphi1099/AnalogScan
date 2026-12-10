@echo off
rem Startet install_tools_windows.ps1 ohne Aenderung der Ausfuehrungsrichtlinie.
rem Optional: install_tools_windows.cmd -VcpkgRoot D:\vcpkg
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install_tools_windows.ps1" %*
set RC=%ERRORLEVEL%
pause
exit /b %RC%
