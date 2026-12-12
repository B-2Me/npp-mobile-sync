@echo off
setlocal
:: One-time installer for NppMobileSync.
:: Creates a junction inside Notepad++'s plugin folder pointing at this repo's
:: build output. Requires elevation ONCE (UAC prompt); afterwards every
:: `cmake --build` is automatically "deployed" - just restart Notepad++.
set "PLUGIN_DIR=%ProgramFiles%\Notepad++\plugins\NppMobileSync"
set "TARGET=%~dp0..\build\bin64\Release"

if not exist "%TARGET%\NppMobileSync.dll" (
    echo NppMobileSync.dll not found at %TARGET% - build Release first.
    pause
    exit /b 1
)

net session >nul 2>&1
if errorlevel 1 (
    echo Requesting elevation...
    powershell -NoProfile -Command "Start-Process -Verb RunAs -FilePath '%~f0' -WorkingDirectory '%~dp0'"
    exit /b 0
)

:: remove legacy junction from the pre-rename name (NppIphoneSync)
if exist "%ProgramFiles%\Notepad++\plugins\NppIphoneSync" (
    rmdir "%ProgramFiles%\Notepad++\plugins\NppIphoneSync" && echo Removed legacy NppIphoneSync junction.
)

if exist "%PLUGIN_DIR%" (
    echo %PLUGIN_DIR% already exists:
    dir "%PLUGIN_DIR%"
    echo Delete it first if you want to re-point the junction.
) else (
    mklink /J "%PLUGIN_DIR%" "%TARGET%" && echo Junction created.
)
pause
