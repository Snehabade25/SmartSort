@echo off
cd /d "%~dp0"
where pythonw >nul 2>nul
if errorlevel 1 (
  start "SmartSort Dashboard Server" /min python dashboard\app.py
) else (
  start "" pythonw dashboard\app.py
)
timeout /t 5 /nobreak >nul
start "" http://127.0.0.1:8765
