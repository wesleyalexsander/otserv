@echo off
cd /d "%~dp0"
echo Iniciando banco de dados (MariaDB + phpMyAdmin)...
docker compose up -d --wait
if errorlevel 1 (
    echo.
    echo Falha ao iniciar. O Docker Desktop esta aberto?
    pause
    exit /b 1
)
echo.
echo Banco pronto em 127.0.0.1:3307
echo phpMyAdmin:  http://127.0.0.1:8080
pause
