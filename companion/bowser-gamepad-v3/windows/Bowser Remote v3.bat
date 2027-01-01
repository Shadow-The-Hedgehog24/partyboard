@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0.."

set "VENV_PYW=%CD%\.venv\Scripts\pythonw.exe"
if exist "%VENV_PYW%" (
    start "" "%VENV_PYW%" "%CD%\bowser_app.py" --remote-gui %*
    exit /b 0
)

where pythonw >nul 2>&1
if %errorlevel% equ 0 (
    start "" pythonw "%CD%\bowser_app.py" --remote-gui %*
    exit /b 0
)

where py >nul 2>&1
if %errorlevel% equ 0 (
    start "" pyw -3 "%CD%\bowser_app.py" --remote-gui %*
    exit /b 0
)

python "%CD%\bowser_app.py" --remote-gui %*
endlocal
