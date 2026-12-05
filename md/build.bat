@echo off
rem Compila la ROM con SGDK 2.11 (C:\SGDK) y arregla la cabecera. Desde PowerShell: & .\build.bat
rem Modos de prueba: build.bat "EXTRA_FLAGS=-DTEST_LOOP"  (antes y despues, limpia.bat: make no recompila si solo cambian los -D)
set GDK=C:\SGDK
set GDK_WIN=C:\SGDK
cd /d "%~dp0"
C:\SGDK\bin\make.exe -f C:\SGDK\makefile.gen %*
if errorlevel 1 exit /b 1
python "%~dp0..\tools\fix_rom_header.py" "%~dp0out\rom.bin"
