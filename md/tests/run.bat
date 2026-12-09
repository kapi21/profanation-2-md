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
rem Objetos: necesita md/src/room_data.c, statics_data.c y ref/out/objetos_esperado.txt (tools/export_md_room.py)
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_objetos.c ..\src\objetos.c ..\src\statics_data.c ..\src\room_data.c ..\src\prota.c ..\src\prota_data.c -o out\test_objetos.exe
if errorlevel 1 exit /b 1
out\test_objetos.exe
if errorlevel 1 exit /b 1
rem Enemigos: necesita md/src/malos_data.c (tools/export_md_malos.py) y ref/out/trazas/piedra2.txt y piedra3.txt (tools/trace_piedra.py)
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_malos.c ..\src\malos.c ..\src\malos_data.c ..\src\objetos.c ..\src\statics_data.c ..\src\prota.c ..\src\prota_data.c -o out\test_malos.exe
if errorlevel 1 exit /b 1
out\test_malos.exe
if errorlevel 1 exit /b 1
rem Choque Abu-enemigos: ref/out/trazas/choque_sala<n>.txt (tools/trace_choque.py)
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_choque.c ..\src\malos.c ..\src\malos_data.c ..\src\objetos.c ..\src\statics_data.c ..\src\prota.c ..\src\prota_data.c -o out\test_choque.exe
if errorlevel 1 exit /b 1
out\test_choque.exe
if errorlevel 1 exit /b 1
rem Cambios de pantalla: ref/out/trazas/cambio_sala<n>.txt (tools/trace_cambio.py)
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_cambio.c ..\src\prota.c ..\src\prota_data.c ..\src\room_data.c ..\src\objetos.c ..\src\statics_data.c -o out\test_cambio.exe
if errorlevel 1 exit /b 1
out\test_cambio.exe
if errorlevel 1 exit /b 1
rem Opciones y SRAM (PRF2), mando, volumen y zonas: sin datos generados
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_opciones.c ..\src\opciones.c -o out\test_opciones.exe
if errorlevel 1 exit /b 1
out\test_opciones.exe
if errorlevel 1 exit /b 1
rem Ajustes de los efectos (editor de sonido): sin datos generados
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_fxajuste.c ..\src\fxajuste.c -o out\test_fxajuste.exe
if errorlevel 1 exit /b 1
out\test_fxajuste.exe
if errorlevel 1 exit /b 1
rem Textos: necesita md/src/fuente_data.c (tools/export_md_marcador.py) y textos_data.c (tools/export_md_textos.py)
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_textos.c ..\src\textos.c ..\src\opciones.c ..\src\fuente_data.c ..\src\textos_data.c -o out\test_textos.exe
if errorlevel 1 exit /b 1
out\test_textos.exe
if errorlevel 1 exit /b 1
rem Mapa de la pausa: necesita md/src/room_data.c (tools/export_md_room.py)
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_mapa.c ..\src\mapa.c ..\src\room_data.c -o out\test_mapa.exe
if errorlevel 1 exit /b 1
out\test_mapa.exe
if errorlevel 1 exit /b 1
rem Guion de la intro: sin datos generados
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_intro.c ..\src\intro.c -o out\test_intro.exe
if errorlevel 1 exit /b 1
out\test_intro.exe
if errorlevel 1 exit /b 1
rem Guion del final: necesita textos_data (TX_END*) y fuente
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_final.c ..\src\final.c ..\src\textos.c ..\src\opciones.c ..\src\fuente_data.c ..\src\textos_data.c -o out\test_final.exe
if errorlevel 1 exit /b 1
out\test_final.exe
if errorlevel 1 exit /b 1
rem Codigo de acceso del easter egg de sonido
gcc -DHOST_TEST -std=c11 -Wall -Wextra -I..\src test_codigo.c ..\src\codigo.c -o out\test_codigo.exe
if errorlevel 1 exit /b 1
out\test_codigo.exe
if errorlevel 1 exit /b 1
