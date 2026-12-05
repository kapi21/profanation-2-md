@echo off
rem Pruebas en PC de la logica sin SGDK (gcc de WinLibs en el PATH). Un bloque por modulo.
cd /d "%~dp0"
if not exist out mkdir out
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_logic.c ..\src\logic.c -o out\test_logic.exe
if errorlevel 1 exit /b 1
out\test_logic.exe
if errorlevel 1 exit /b 1
