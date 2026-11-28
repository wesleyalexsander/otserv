@echo off
rem Compila o TFS 1.4.2 (server\vc17\theforgottenserver.sln, Release x64) e copia o .exe e as DLLs para server\.
rem Na primeira vez instala as dependencias no vcpkg (C:\vcpkg, x64-windows), o que demora.
rem   compilar-servidor.bat          -> pouca memoria (mais lento)
rem   compilar-servidor.bat rapido   -> usa todos os nucleos (gasta bem mais memoria)
setlocal
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :no_vs
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -prerelease -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do set "MSBUILD=%%i"
if not defined MSBUILD goto :no_vs

if not exist "C:\vcpkg\vcpkg.exe" (
    echo vcpkg nao encontrado em C:\vcpkg.
    goto :fail
)

echo Instalando/verificando dependencias do servidor...
"C:\vcpkg\vcpkg.exe" install boost-iostreams:x64-windows boost-asio:x64-windows boost-system:x64-windows boost-filesystem:x64-windows boost-variant:x64-windows boost-lockfree:x64-windows cryptopp:x64-windows fmt:x64-windows luajit:x64-windows libmariadb:x64-windows pugixml:x64-windows --recurse
if errorlevel 1 goto :fail

set "PARALLEL=/m:1 /p:CL_MPCount=2"
if /i "%~1"=="rapido" set "PARALLEL=/m"

echo.
echo Compilando servidor (Release ^| x64)...
"%MSBUILD%" "server\vc17\theforgottenserver.sln" /p:Configuration=Release /p:Platform=x64 /p:VcpkgRoot=C:\vcpkg\ %PARALLEL% /nologo /v:minimal
if errorlevel 1 goto :fail

set "OUT=server\vc17\x64\Release"
if not exist "%OUT%\theforgottenserver-x64.exe" (
    echo Executavel nao encontrado em %OUT%.
    goto :fail
)

rem guarda o executavel oficial da release 1.4.2 uma unica vez
if exist "server\theforgottenserver-x64.exe" if not exist "server\theforgottenserver-x64.release.exe" (
    copy /y "server\theforgottenserver-x64.exe" "server\theforgottenserver-x64.release.exe" >nul
)

copy /y "%OUT%\theforgottenserver-x64.exe" "server\" >nul || goto :fail
copy /y "%OUT%\*.dll" "server\" >nul

echo.
echo Servidor compilado e copiado para server\theforgottenserver-x64.exe
echo (o executavel original da release ficou em server\theforgottenserver-x64.release.exe)
pause
exit /b 0

:no_vs
echo Visual Studio com MSBuild nao encontrado.
:fail
echo.
echo FALHOU.
pause
exit /b 1
