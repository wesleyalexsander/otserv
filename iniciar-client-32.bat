@echo off
rem Abre o client 32 bits (otclient_gl.exe; se nao houver, o otclient_dx.exe).
cd /d "%~dp0client"
if exist otclient_gl.exe (
    start "" ".\otclient_gl.exe"
) else if exist otclient_dx.exe (
    start "" ".\otclient_dx.exe"
) else (
    echo Client 32 bits nao compilado. Rode compilar-client.bat 32
    pause
)
