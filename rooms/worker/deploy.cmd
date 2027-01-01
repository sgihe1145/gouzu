@echo off
setlocal
cd /d "%~dp0"
set WRANGLER_SEND_METRICS=false
set WRANGLER_HIDE_BANNER=true
where node >nul 2>&1 || (echo Install Node.js 24 LTS first. & pause & exit /b 1)
call npm ci --ignore-scripts --no-audit --no-fund || goto fail
node setup.mjs --check || goto fail
call node_modules\.bin\wrangler.cmd whoami --json >nul 2>&1
if errorlevel 1 call node_modules\.bin\wrangler.cmd login --scopes account:read user:read workers_scripts:write
if errorlevel 1 goto fail
node setup.mjs --deploy || goto fail
start "" notepad.exe "%CD%\private\connect.txt"
exit /b 0
:fail
echo Deployment not verified. Check the messages above.
pause
exit /b 1
