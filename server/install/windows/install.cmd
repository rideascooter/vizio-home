@echo off
REM Install vizio-home on Windows: start at login + self-heal every 5 minutes.
REM Double-click this file (no admin needed).
setlocal
set HERE=%~dp0

echo Installing vizio-home auto-start...

REM 1) Start at login via the Startup folder.
set STARTUP=%APPDATA%\Microsoft\Windows\Start Menu\Programs\Startup
copy /Y "%HERE%vizio-home.vbs" "%STARTUP%\vizio-home.vbs" >nul
echo   - Added to Startup (runs at login).

REM 2) Keep-alive task: restart it within 5 min if it ever stops.
schtasks /Create /TN "VizioHomeKeepAlive" /TR "wscript.exe \"%HERE%ensure.vbs\"" /SC MINUTE /MO 5 /F
echo   - Registered keep-alive task (every 5 minutes).

REM 3) Start it now.
wscript.exe "%HERE%vizio-home.vbs"
echo   - Started.

echo.
echo Done. Open http://localhost:8777/setup to configure.
schtasks /Query /TN "VizioHomeKeepAlive" >nul 2>&1 && echo Keep-alive task verified: OK || echo WARNING: keep-alive task not found.
pause
