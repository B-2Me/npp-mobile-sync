@echo off
:: Double-click installer for NppMobileSync - per-user deploy, no admin needed.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0deploy.ps1" %*
echo.
pause
