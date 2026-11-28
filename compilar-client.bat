@echo off
rem Compila o OTCv8 (client\vc16\otclient.vcxproj). O .exe sai na raiz de client\.
rem   compilar-client.bat          -> OpenGL   (otclient_gl.exe)
rem   compilar-client.bat dx       -> DirectX  (otclient_dx.exe)
rem   compilar-client.bat gl rapido -> usa todos os nucleos (gasta bem mais memoria)
setlocal
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :no_vs
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -prerelease -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do set "MSBUILD=%%i"
if not defined MSBUILD goto :no_vs

if not exist "C:\vcpkg\installed\x86-windows-static\include\boost" (
    echo Dependencias do client nao encontradas em C:\vcpkg ^(x86-windows-static^).
    goto :fail
)

set "CONFIG=OpenGL"
set "EXE=otclient_gl.exe"
if /i "%~1"=="dx" (
    set "CONFIG=DirectX"
    set "EXE=otclient_dx.exe"
)

rem pouca memoria: 1 projeto por vez e 2 arquivos em paralelo
set "PARALLEL=/m:1 /p:CL_MPCount=2"
if /i "%~2"=="rapido" set "PARALLEL=/m"

echo Compilando client (%CONFIG% ^| Win32)...
echo.
"%MSBUILD%" "client\vc16\otclient.vcxproj" /p:Configuration=%CONFIG% /p:Platform=Win32 /p:VcpkgRoot=C:\vcpkg\ %PARALLEL% /nologo /v:minimal
if errorlevel 1 goto :fail

echo.
echo Client compilado: client\%EXE%
pause
exit /b 0

:no_vs
echo Visual Studio com MSBuild nao encontrado.
:fail
echo.
echo FALHOU.
pause
exit /b 1
