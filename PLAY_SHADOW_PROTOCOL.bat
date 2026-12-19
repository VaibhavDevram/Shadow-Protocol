@echo off
set PATH=C:\msys64\ucrt64\bin;%PATH%
cd /d "%~dp0"
start "" "%~dp0build\ShadowProtocol.exe"
