@echo off
cd /d "%~dp0client"
if exist otclient_gl.exe (
    start "" otclient_gl.exe
) else if exist otclient_dx.exe (
    start "" otclient_dx.exe
) else (
    echo Client nao compilado. Abra client\vc16\otclient.sln no Visual Studio e compile.
    pause
)
