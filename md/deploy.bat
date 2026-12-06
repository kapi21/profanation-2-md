@echo off
rem Compila la ROM y la envia al Mega EverDrive Pro por USB (megalink de Krikzz, en OPA_SMS).
rem Funciona con el juego en marcha porque main() llama a msu_drv(); si no, la EverDrive tiene que estar en su menu.
cd /d "%~dp0"
call "%~dp0build.bat" %*
if errorlevel 1 exit /b 1
copy /y out\rom.bin out\rom.md >nul
"C:\@MIS PROYECTOS\OPA_SMS\everdrive\megalink.exe" out\rom.md
