@echo off
cd /d "%~dp0"
set "GOUZU_FONT_PATH=%~dp0HarmonyOSHans.ttf"
set "FONTCONFIG_PATH=%~dp0etc\fonts"
start "" "%~dp0gouzu.exe"
