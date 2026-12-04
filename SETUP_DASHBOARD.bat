@echo off
cd /d "%~dp0"
echo ==============================================
echo SmartSort Dashboard - First Time Setup
echo ==============================================
where python >nul 2>nul
if errorlevel 1 (
  echo Python was not found. Install Python 3.10 or newer and enable Add Python to PATH.
  pause
  exit /b 1
)
echo Installing Python packages...
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
if errorlevel 1 (
  echo Package installation failed. Check your internet connection and Python installation.
  pause
  exit /b 1
)
where g++ >nul 2>nul
if errorlevel 1 (
  echo.
  echo WARNING: g++ was not found in PATH.
  echo Install MinGW-w64 GCC and add its bin folder to PATH before launching SmartSort.
  pause
  exit /b 1
)
echo.
echo Setup completed. Double-click SmartSort Dashboard.vbs to open the application.
pause
