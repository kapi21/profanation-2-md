@echo off
rem Borra los objetos compilados. Usar antes y despues de compilar un modo de prueba (-D...):
rem make no recompila si solo cambian los flags y se mandaria la ROM de prueba a la consola.
cd /d "%~dp0"
if exist out\src\*.o del /q out\src\*.o
if exist out\src\*.d del /q out\src\*.d
if exist out\src\boot\*.o del /q out\src\boot\*.o
