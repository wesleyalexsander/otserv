@echo off
rem Abre o client 64 bits (otclient_gl64.exe).
cd /d "%~dp0client"
if exist otclient_gl64.exe (
    start "" ".\otclient_gl64.exe"
) else (
    echo Client 64 bits nao compilado. Rode compilar-client.bat 64
    pause
)
