@echo off
setlocal

cd /d "%~dp0\.."

if exist .venv\Scripts\activate.bat (
    call .venv\Scripts\activate.bat
)

set PYTHONPATH=%CD%\python;%PYTHONPATH%
python -m carsick_ui.main

if errorlevel 1 (
    echo.
    echo [ERROR] GUI failed to start.
    pause
)
