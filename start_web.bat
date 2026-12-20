@echo off
cd /d "%~dp0"
echo ============================================================
echo   WebCarController - Local Web Server (http://localhost:8000)
echo   Buka URL ini di Google Chrome atau Microsoft Edge
echo ============================================================
echo.

python --version >nul 2>nul
if %errorlevel%==0 (
  start "" "http://localhost:8000"
  python -m http.server 8000
  goto :eof
)

py --version >nul 2>nul
if %errorlevel%==0 (
  start "" "http://localhost:8000"
  py -m http.server 8000
  goto :eof
)

where npx >nul 2>nul
if %errorlevel%==0 (
  start "" "http://localhost:8000"
  npx --yes serve -l 8000 .
  goto :eof
)

start "" "http://localhost:8000"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0server.ps1" -Port 8000
