@echo off
rem VENA 1.0: open the launcher. Needs Python 3.10+ (python.org, "Add to PATH").
cd /d "%~dp0"
where python >nul 2>nul
if errorlevel 1 (
  echo Python не найден. Поставьте Python 3.10+ с python.org и отметьте "Add python.exe to PATH".
  start "" "https://www.python.org/downloads/"
  pause
  exit /b 1
)
python "tools\vena_launcher.py"
if errorlevel 1 pause
