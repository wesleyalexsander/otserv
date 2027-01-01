@echo off
rem Compila o OTCv8 (client\vc16\otclient.vcxproj). Os .exe saem na raiz de client\.
rem   compilar-client.bat           -> 32 e 64 bits (otclient_gl.exe e otclient_gl64.exe)
rem   compilar-client.bat 32        -> so 32 bits   (otclient_gl.exe)
rem   compilar-client.bat 64        -> so 64 bits   (otclient_gl64.exe)
rem   compilar-client.bat dx        -> DirectX 32 bits (otclient_dx.exe)
rem   acrescente "rapido" (ex.: compilar-client.bat 64 rapido) para usar todos os nucleos (gasta bem mais memoria)
setlocal
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :no_vs
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -prerelease -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do set "MSBUILD=%%i"
if not defined MSBUILD goto :no_vs

rem pouca memoria: 1 projeto por vez e 2 arquivos em paralelo
set "PARALLEL=/m:1 /p:CL_MPCount=2"
if /i "%~1"=="rapido" set "PARALLEL=/m"
if /i "%~2"=="rapido" set "PARALLEL=/m"

set "ALVO=ambos"
if /i "%~1"=="32" set "ALVO=32"
if /i "%~1"=="64" set "ALVO=64"
if /i "%~1"=="x64" set "ALVO=64"
if /i "%~1"=="dx" set "ALVO=dx"

if "%ALVO%"=="dx" (
    call :build DirectX Win32 x86-windows-static otclient_dx.exe || goto :fail
    goto :ok
)
if not "%ALVO%"=="64" (
    call :build OpenGL Win32 x86-windows-static otclient_gl.exe || goto :fail
)
if not "%ALVO%"=="32" (
    call :build OpenGL x64 x64-windows-static otclient_gl64.exe || goto :fail
)

:ok
echo.
echo Pronto.
pause
exit /b 0

rem :build config plataforma triplet exe
:build
if not exist "C:\vcpkg\installed\%~3\include\boost" (
    echo Dependencias do client nao encontradas em C:\vcpkg ^(%~3^).
    exit /b 1
)
echo.
echo Compilando client (%~1 ^| %~2)...
echo.
"%MSBUILD%" "client\vc16\otclient.vcxproj" /p:Configuration=%~1 /p:Platform=%~2 /p:VcpkgRoot=C:\vcpkg\ %PARALLEL% /nologo /v:minimal
if errorlevel 1 exit /b 1
echo Client compilado: client\%~4
exit /b 0

:no_vs
echo Visual Studio com MSBuild nao encontrado.
:fail
echo.
echo FALHOU.
pause
exit /b 1
