# HANDOFF - Profanation 2 MD (port a Mega Drive)

_Última sesión: 2026-12-05. Proyecto arrancado en local: plantilla SGDK, git local, referencia del original compilada y ejecutándose en un Z80 emulado. **Sin código del port todavía.**_

## Estado
- Port de *Profanation 2: Escape from Abu Simbel* (Amstrad CPC, 2017; 4MHz y LordFred) a Mega Drive con SGDK 2.11.
- **Solo local** (como mucho repo privado en GitHub) hasta tener permiso de 4MHz. No hay versión oficial de MD (Jaime lo comprobó el 5-dic-2026).
- Plantilla del kit copiada (`md/`, `tools/fix_rom_header.py`, `.gitignore`): `md\tests\run.bat` pasa y `md\build.bat` compila (ROM de 128 KB con `msu_drv`). Aún no se ha probado en consola.
- Git local (identidad `kapi21` + noreply), sin remote y **sin ningún commit todavía**.
- Análisis del código original: [docs/analisis-codigo.md](docs/analisis-codigo.md).

## Derechos (pendiente)
- No hay licencia. Antes de publicar nada: permiso por escrito de 4MHz (Javier García Navarro) para el código, los gráficos, la música y el nombre (*Abu Simbel Profanation* es de Dinamic). El mensaje se redactará más adelante.
- Procedencia del zip: sin anotar.

## Referencia del original (CPC)
- `py -3.11 tools/build_ref.py [en|es|todos]` → `ref/out/profa2_<idioma>.sna` (snapshot v2, 64 KB) + `.sym` (símbolos de WinAPE).
  - Copia el fuente a `ref/out/src_<idioma>/` y lo adapta para **rasm 3.3.4** (`herramientas/bin/rasm_w64.exe`, descargado de GitHub EdouardBERGE/rasm): `READ` pasa a `INCLUDE`, se quita `WRITE DIRECT`, `&hex` pasa a `#hex`, se quita el punto de `.etiqueta` y las macros se reescriben con `{param}`. Se añade `BUILDSNA` y se compila con `-m` (Maxam: de izquierda a derecha, como WinAPE). `original/` no se toca.
  - Trampa resuelta: con `-m`, `WAIT_CYCLES` tiene que ir con paréntesis completos. Si no, el relleno crece 1,4 KB y el código pisa el marcador en `#4000`. El código acaba en `FIN_BUFFER = #3E65`.
  - Pendiente: comparar byte a byte con lo que ensambla WinAPE (F3, abrir `winape-wrapper.asm`, F9) para confirmar la conversión.
- `py -3.11 tools/ref_emu.py [sna] [segundos] [png] [teclas]`: ejecuta el snapshot en un Z80 emulado (módulo `z80` de Python; modelo de CPC sacado de `OPA_SMS/tools/cpc_intro_emu.py`) y pinta una franja por cada configuración del CRTC. **Funciona**: a los 6 s se ve el texto de la intro y a los 40 s «4mhz.es · lordfred present» con las columnas. La zona de juego (R12=#30, R9=7) todavía sale negra: el render de las franjas está por afinar.
- `tools/check_arkos.py`: compara el AY del juego emulado con `OPA_SMS/tools/arkos.py` (sin modificarlo). Música del menú: base `#7100` (la detecta sola) y **2.540 de 2.965 fotogramas iguales**. Los que fallan son fotogramas sueltos, cada ~15, solo en el byte bajo del tono (R0/R2/R4): probablemente un desfase al cambiar de nota. Volumen, mezclador y ruido coinciden siempre. La canción del juego (`#74CB`) no se ha comprobado porque en el menú no suena.
- `tools/cpc.py`: las 32 tintas hardware y el orden de bits del modo 0. Validada contra la tabla firmware→hardware de la ROM del 6128 (`#0D99`, los 27 colores coinciden).
  - **La tabla de OPA (`cpc_render.HW`) está mal en `#41`, `#48` (negro) y `#43` (magenta pastel) y no tiene `#50`-`#52`.** Lo correcto es blanco, púrpura, amarillo pastel; Profanation 2 usa `#52`. No se ha tocado OPA.
- `tools/capture_winape.ps1`: abre un `.sna` en WinAPE y captura su ventana (busca la ventana visible más grande: `MainWindowHandle` es la oculta de Delphi). **PrintWindow da negro** incluso con el CPC recién arrancado, y la captura de pantalla no sirve (Windows no deja traer la ventana al frente). Para comprobar en WinAPE, mirarlo a mano.

## WinAPE (`E:\Amstrad\Emuladores\WinAPE20B2`)
- 5-dic: daba un error al arrancar. Su `WinAPE.ini` se **renombró a `WinAPE.ini.bak`** (no se borró).
- A su carpeta `ROM` le faltaban `OS6128` y `BASIC1-1`. Se crearon `ROM\OS6128.ROM` y `ROM\BASIC1-1.ROM` partiendo `Caprice32\rom\cpc6128.rom` (32 KB = firmware + BASIC). Sigue faltando `AMSDOS` (para discos).
- Sin comprobar a ojo que arranque bien con el firmware nuevo: falta que Jaime lo mire.

## Herramientas
- SGDK 2.11 en `C:\SGDK`; Python 3.11 (`py -3.11`) con numpy, Pillow y `z80`.
- rasm en `herramientas/bin/` (fuera de git: bajar `rasm_w64.exe` v3.3.4 de https://github.com/EdouardBERGE/rasm/releases si falta).
- De OPA (solo lectura): `arkos.py`, `mdgfx.py` (tramas, paleta de MD), `cpc_render.py`, `megalink`, BlastEm.
- Ollama: probado como segunda opinión. **No fiarse para datos**: dio mal la tabla de tintas del CPC (`#40` = negro). En la revisión de código no encontró nada real. Contrastar siempre.

## Archivos
- `original/`: zip y fuente extraído (fuera de git; no modificar).
- `ref/out/`: referencia compilada, capturas y pruebas (fuera de git; se regenera).
- `md/`: el port en SGDK (de momento, la plantilla).
- `tools/`: herramientas propias en Python/PowerShell.
- `ROADMAP.md`: plan por fases.
