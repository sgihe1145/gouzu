@echo off
cd /d "%~dp0"
powershell -NoProfile -File "%~dp0restore-windows.ps1"
if errorlevel 1 echo Restore failed. Review the PowerShell script and error above.
pause
