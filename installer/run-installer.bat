@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-webcam-qr.ps1"
exit /b %ERRORLEVEL%
