@echo off
setlocal
cd /d "%~dp0"

set "PY_CMD="
where py >nul 2>nul && set "PY_CMD=py -3"
if "%PY_CMD%"=="" (
    where python >nul 2>nul && set "PY_CMD=python"
)
if "%PY_CMD%"=="" (
    echo [ERROR] Python 3 not found. Install Python 3.10+ from https://www.python.org/downloads/
    pause
    exit /b 1
)

if not exist ".venv\Scripts\python.exe" (
    echo Creating local virtual environment and installing bleak for Windows BLE...
    %PY_CMD% -m venv .venv || exit /b 1
    ".venv\Scripts\python.exe" -m pip install --upgrade pip >nul 2>nul
    ".venv\Scripts\python.exe" -m pip install -r requirements.txt || exit /b 1
)

if "%~1"=="--cli" (
    ".venv\Scripts\python.exe" ble_scanner.py %*
) else (
    start "" ".venv\Scripts\pythonw.exe" ble_scanner.py %*
)
