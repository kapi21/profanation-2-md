@echo off
rem Pruebas en PC de la logica sin SGDK (gcc de WinLibs en el PATH). Un bloque por modulo.
cd /d "%~dp0"
if not exist out mkdir out
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_logic.c ..\src\logic.c -o out\test_logic.exe
if errorlevel 1 exit /b 1
out\test_logic.exe
if errorlevel 1 exit /b 1
rem Prota: necesita md/src/prota_data.c y ref/out/trazas/trazas.txt (tools/trace_prota.py y tools/export_md_prota.py)
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_prota.c ..\src\prota.c ..\src\prota_data.c -o out\test_prota.exe
if errorlevel 1 exit /b 1
out\test_prota.exe
if errorlevel 1 exit /b 1
