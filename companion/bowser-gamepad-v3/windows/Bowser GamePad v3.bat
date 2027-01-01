@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0.."

set "VENV_DIR=%CD%\.venv"
set "VENV_PY=%VENV_DIR%\Scripts\python.exe"
set "VENV_PYW=%VENV_DIR%\Scripts\pythonw.exe"

if not exist "%VENV_PY%" (
    echo [Bowser GamePad v3] First-time setup: creating Python virtual environment...
    where py >nul 2>&1
    if !errorlevel! equ 0 (
        py -3 -m venv "%VENV_DIR%"
    ) else (
        python -m venv "%VENV_DIR%"
    )
    if not exist "%VENV_PY%" (
        echo ERROR: Python 3.10+ not found! Install Python 3 from https://www.python.org/downloads/
        pause
        exit /b 1
    )
)

"%VENV_PY%" -c "import dolphin_memory_engine" >nul 2>&1
if %errorlevel% neq 0 (
    echo [Bowser GamePad v3] Installing dolphin-memory-engine...
    "%VENV_PY%" -m pip install --upgrade pip >nul 2>&1
    "%VENV_PY%" -m pip install dolphin-memory-engine
)

if exist "%VENV_PYW%" (
    start "" "%VENV_PYW%" "%CD%\bowser_app.py" %*
) else (
    "%VENV_PY%" "%CD%\bowser_app.py" %*
)
endlocal
