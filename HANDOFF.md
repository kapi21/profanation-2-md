# HANDOFF - Profanation 2 MD (port a Mega Drive)

_Última sesión: 2026-12-05. Proyecto arrancado en local: plantilla SGDK, git local, referencia del original compilada y **jugable en un Z80 emulado** (intro, menú y partida con teclas). **Sin código del port todavía.**_

## Estado
- Port de *Profanation 2: Escape from Abu Simbel* (Amstrad CPC, 2017; 4MHz y LordFred) a Mega Drive con SGDK 2.11.
- **Solo local** (como mucho repo privado en GitHub) hasta tener permiso de 4MHz. No hay versión oficial de MD (Jaime lo comprobó el 5-dic-2026).
- Plantilla del kit copiada (`md/`, `tools/fix_rom_header.py`, `.gitignore`): `md\tests\run.bat` pasa y `md\build.bat` compila (ROM de 128 KB con `msu_drv`). Aún no se ha probado en consola.
- Git local (identidad `kapi21` + noreply), sin remote. Primer commit `0e7a3d2`.
- Análisis del código original: [docs/analisis-codigo.md](docs/analisis-codigo.md).

## Derechos (pendiente)
- No hay licencia. Antes de publicar nada: permiso por escrito de 4MHz (Javier García Navarro) para el código, los gráficos, la música y el nombre (*Abu Simbel Profanation* es de Dinamic). El mensaje se redactará más adelante.
- Procedencia del zip: sin anotar.

## Referencia del original (CPC)
- `py -3.11 tools/build_ref.py [en|es|todos]` → `ref/out/profa2_<idioma>.sna` (snapshot v2, 64 KB) + `.sym` (símbolos de WinAPE).
  - Copia el fuente a `ref/out/src_<idioma>/` y lo adapta para **rasm 3.3.4** (`herramientas/bin/rasm_w64.exe`, descargado de GitHub EdouardBERGE/rasm): `READ` pasa a `INCLUDE`, se quita `WRITE DIRECT`, `&hex` pasa a `#hex`, se quita el punto de `.etiqueta` y las macros se reescriben con `{param}`. Se añade `BUILDSNA` y se compila con `-m` (Maxam: de izquierda a derecha, como WinAPE). `original/` no se toca.
  - Trampa resuelta: con `-m`, `WAIT_CYCLES` tiene que ir con paréntesis completos. Si no, el relleno crece 1,4 KB y el código pisa el marcador en `#4000`. El código acaba en `FIN_BUFFER = #3E65`.
  - Pendiente: comparar byte a byte con lo que ensambla WinAPE (F3, abrir `winape-wrapper.asm`, F9) para confirmar la conversión.
- `py -3.11 tools/ref_emu.py [sna] [segundos] [png] [teclas]`: ejecuta el snapshot en un Z80 emulado (módulo `z80`; modelo de CPC sacado de `OPA_SMS/tools/cpc_intro_emu.py`) y guarda la pantalla.
  - **Render lógico**, no línea a línea. El juego parte la pantalla reprogramando el CRTC con esperas contadas al ciclo (6 interrupciones `myInt0`..`myInt5`; un cuadro de juego con R4=#12, R9=7 y otro de marcador con R4=58, R9=1). El módulo `z80` cuenta T-states sin las esperas de memoria del CPC: un CRTC por líneas se desincroniza (probado: cuadros de 142 a 306 líneas). Por eso se lee `Sig_Interrupcion` antes de cada interrupción y se guarda el CRTC, las tintas y el modo de la zona de juego (antes de `myInt3`) y del marcador (antes de `myInt5`).
  - Juego arriba (`#C000`, 128×128 px de modo 0) y marcador debajo (`#4000`, 64 líneas): el VSYNC (R7=48) cae en el cuadro del marcador.
  - Teclas: `"f0-f1:tecla"` (fotogramas a 50 Hz, nombres en `TECLAS`). Secuencia probada: `"3600-3610:espacio,4000-4010:3"`. A los ~70 s se llega al menú (1 intro, 2 música, 3 empezar) y en el fotograma ~4100 a la primera pantalla del templo. Con `derecha` el prota se mueve (SPRITE0 X `#08` → `#0E`).
  - Quedan rayas de sprites a medio redibujar porque la memoria se lee al final del fotograma.
- `tools/check_arkos.py`: compara el AY del juego emulado con `OPA_SMS/tools/arkos.py` (sin modificarlo).
  - Menú (`SNG_MENU`, base `#7100`, se detecta sola): **2.540 de 2.965 fotogramas iguales**. Los fallos son fotogramas sueltos, cada ~15, solo en el byte bajo del tono (R0/R2/R4).
  - Partida (`SNG_INGAME`, `#74CB`): 812 de 1.998. El canal A coincide (R8 sin fallos, R0 con el mismo fallo suelto). Los fallos se concentran en B/C, ruido y mezclador: casi seguro son los efectos (gotas, saltos), que `check_arkos` no reproduce. Comprobarlo al convertir los efectos.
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
