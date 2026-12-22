@echo off
setlocal

if not exist "build\MyFrame.exe" (
    echo MyFrame.exe not found. Run scripts\build.bat first.
    exit /b 1
)

if not exist "build\sensor-helper\MyFrame.SensorHelper.exe" (
    echo Sensor helper not found. Run scripts\build.bat first.
    exit /b 1
)

where ISCC.exe >nul 2>nul
if errorlevel 1 (
    echo Inno Setup compiler ISCC.exe was not found in PATH.
    exit /b 1
)

ISCC.exe installer\MyFrame.iss
if errorlevel 1 exit /b %errorlevel%

echo Installer packaging completed.
