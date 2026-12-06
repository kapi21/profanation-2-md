# HANDOFF - Profanation 2 MD (port a Mega Drive)

_Última sesión: 2026-12-06: enemigos de patrulla (176 de 220 portados, con gotas; pinchos hechos); puzle de la sala 13 (`objetos.c`, `puzzleTrigger`) y piedras que desaparecen. Antes, 2026-12-05 (noche). **Objetos de la zona 1** (constructores, coger llaves al marcador), **piedras que se deshacen** (primer enemigo) y **puertas** (tramas que abren puertas, en la misma pantalla o enseñando otra). Todo probado en consola con visto bueno de Jaime; commits `2912792` … `d2c8d60`, **sin push** (5 por delante de origin). Antes, ese día: prototipo 1, zona 1 de pantallas y modo desarrollo._

## Estado
- Port de *Profanation 2: Escape from Abu Simbel* (Amstrad CPC, 2017; 4MHz y LordFred) a Mega Drive con SGDK 2.11.
- **Solo privado** (repo https://github.com/kapi21/profa-md, `master`; origin en `b75f087`, local en `d2c8d60`: falta push) hasta tener permiso de 4MHz. No hay versión oficial de MD (Jaime lo comprobó el 5-dic-2026). No se distribuye la ROM.
- Plantilla del kit (`md/`, `tools/fix_rom_header.py`, `.gitignore`): `md\tests\run.bat` pasa (prota: 996/996 pasos iguales al original) y `md\build.bat` compila. Carga por USB con el juego en marcha (`md\deploy.bat`) y SRAM funcionan en la Mega EverDrive Pro.
- Git con identidad `kapi21` + noreply. Commits del 5-dic: `0e7a3d2` … `fef0548` (prototipo 1, 13), y por la tarde `8948d03` (zona 1) y `b75f087` (modo desarrollo); por la noche `2912792` (salas 1-54 exportadas), `d8d59e9` (objetos), `6105241` (llaves), `fbedede` (piedras) y `d2c8d60` (puertas). Todo probado en consola con visto bueno de Jaime.
- **Diario de desarrollo:** [docs/diario.md](docs/diario.md), una entrada por sesión, en tono compartible con 4MHz (pedido por Jaime el 5-dic-2026). Añadir la entrada del día al cerrar cada sesión.
- Análisis del código original: [docs/analisis-codigo.md](docs/analisis-codigo.md). Plan del prototipo (pasos 1-6 hechos): [docs/plan-prototipo.md](docs/plan-prototipo.md).

## Pendiente / próximos pasos
1. ~~Puzle de la sala 13 y cambio de zona~~ **hecho (6-dic)**, probado en consola. Falta: salas 14+ jugables de verdad (zona 2), enemigos de `muere_por_puzzle` (SPRITE2/3/5, hoy sin efecto).
2. **Enemigos pendientes** (`H Malos.asm`): solo la flecha (`Update_Flecha_*`, 6 en zona 1). Portados los pinchos (`Update_Pinchos*`; solo se dibujan mientras salen y bajan, en reposo no se ven: `visible` en `malos.c`), la gota (`Update_Gota_*`, 6-dic, sprites 2x8 con filas seguidas, sin sonido aún), la patrulla (`Update_Malo_Px`/`_Wait`: pájaro, hacha, bola, lápida, anillo, rayo, serpiente, momia, escorpión, cuca, araña, pirana) y la piedra. Los tipos sin portar salen con `UPD_NADA` (no se dibujan ni chocan). Teletransportes de la zona 2 (objetos 34/35, TODO en `tramaTrigger`).
   - **Piedras (6-dic-2026, Jaime lo vio en el original):** al acabar de caer (16 líneas: suelo o pinchos) desaparecen. Hecho en `updatePiedraCayendo` (`visible = 0` al llegar a `desp == 16`); pruebas en PC pasan. Visto en consola (6-dic).
3. Pantallas 34 y 38 (supertiles a medio tile; ya están exportadas las demás de 1 a 54, menos la intro 27-29).
4. Sonido (AY → FM con el método de OPA; `mundo.fx` ya guarda el efecto pedido: SND_COGER 6, SND_ABRIR 4, SND_PLATAFORMA 5) y menú/intro; final sin vidas (`OUTTRO`).
5. Mapa (extra MD), cabecera de la ROM con nombre propio (`md/src/boot/` fuera de git: «SAMPLE PROGRAM»).
6. Menores: comparar rasm con WinAPE; mensaje de permiso a 4MHz (aplazado por Jaime).

## Controles en Mega Drive (decididos por Jaime el 5-dic-2026)
| Mando MD | Acción | Original (CPC, `H Prota.asm`) |
|---|---|---|
| Izquierda / derecha | Andar | cursores / joystick |
| A | Salto corto (con dirección, en diagonal) | abajo (`PATH_SALTO_*_CORTO`) |
| B | Salto largo (con dirección, en diagonal) | arriba (`PATH_SALTO_*`) |
| Arriba / abajo | **Decidido 5-dic:** dos modos, como en OPA. *Modo MD*: la cruceta arriba/abajo no hace nada y solo saltan A/B. *Modo CPC*: arriba/abajo saltan como en el original. Selector: botón C (hecho). | arriba / abajo |
| C | **Hoy cambia de modo CPC/MD** (el mapa queda para más adelante) | — |
| Start | Pausa (al soltarlo; mientras está pulsado el juego se para). **Mantenido 3 s: modo desarrollo** (decidido por Jaime el 5-dic, ver abajo) | ESC |
| Start + izq/der | Solo en modo desarrollo: pantalla anterior/siguiente | — |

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
- `tools/profa_pantallas.py`: port de `Pinta_Pantalla` que lee los datos de la memoria del original ya ensamblado e inicializado (`MAPA_PANTALLAS`, `MAPA_STILES`, tiles en `#5000`/`#6000`), así no se reinterpreta el ensamblador.
  - Formato: supertiles con cabecera (bit 7 = juego de tiles 2, ancho, alto); bit 7 del tipo = espejo; bit 7 de `y` = último par. Tile n → n−1 del juego, con las filas en orden 0,1,3,2,6,4,5,7. Fondo: tinta 15.
  - `Tramas_PuzzlesP1`: supertiles extra en 14 pantallas. Los de la 4, 8, 9 y 11 salen de punteros que se eligen al azar al empezar la partida (puzle de colores).
  - Peculiaridad del original: en `Asigna_Durezas`/`Lee_Durezas` los 2 bits del resto salen invertidos (columnas 1↔2 de cada grupo de 4 dentro del byte). Se compensa al leer; `dureza()` da la lógica.
  - **Pantallas 34 y 38: supertiles en x=140 y x=172**, medio tile fuera de la rejilla de 8. En la MD no caben en tiles tal cual: decidir cuando toque (desplazar o tiles combinados).
- `tools/check_pantallas.py`: para cada pantalla, el emulador fuerza `A` = n al entrar en `Pinta_Pantalla` y compara en `fin_stiles_pp` la VRAM `#C000` y `MAPA_DUREZAS` con el port. **55 de 55 idénticas.** (`ref_emu.py` admite paradas: `cpc.parada(símbolo, función)`.)
- `tools/export_md_room.py [pantallas]` → `md/src/room_data.c/.h` (fuera de git): tiles de MD 8×8 (tile del CPC doblado de ancho, tinta i = índice i), mapa 32×16 con `0x800` = espejo, durezas lógicas, navegación y paleta. Comprueba que lo exportado, decodificado, es igual al port. Vista previa en `ref/out/md_previa/`. Pantalla 1: 93 tiles.
  - Paleta: `TINTAS_JUEGO` es la única del juego (`TINTAS_JUEGO1-4` son el fundido). **La tinta 0 es verde (`#56`)** y el fondo y el borde son la tinta 15 (negro). En los tiles se **intercambian las tintas 0 y 15**: índice 0 de la MD = negro (transparente; el fondo del VDP es PAL0[0]) e índice 15 = verde. Los sprites tendrán su propio reparto.
- **ROM 1 (paso 2 del plan, 5-dic):** `md/src/main.c` pinta la pantalla 1 en H32, plano B desde la fila 2, con PAL0. Captura en BlastEm correcta. **Probada en consola (Mega EverDrive Pro): visto bueno de Jaime el 5-dic, colores correctos.** La cabecera sigue siendo la de SGDK («SAMPLE PROGRAM») porque `md/src/boot/` está fuera de git.
- **Trazas del prota (paso 3 del plan, 5-dic):** `py -3.11 tools/trace_prota.py [secuencia ...]` → `ref/out/trazas/<secuencia>.json` (fuera de git).
  - En cada llamada a `Update_Prota` que actualiza (`SEMAFORO_SPR_INT_PROTA == DIFICULTAD` e `IX = SPRITE0`) guarda el estado de entrada y el de salida (parada temporal en la dirección de retorno, comprobando SP). Estado: los 22 bytes de `SPRITE0` (`_DSPR` y `_PATH` también como etiqueta + desplazamiento), `TECLADO0`, `Pas_Interrupcion`, pantalla, navegación, `Pantalla_Siguiente`, `CHECK_OBJETO` y las durezas (por versión).
  - 13 secuencias, unos 950 pasos: reposo, andar a los dos lados, contra la pared, saltos corto y largo en vertical y en diagonal a los dos lados, arriba/abajo mantenidos y un paseo. Salen los 8 `DSPR_PROTA_*` del prota vivo y los 6 `PATH_SALTO_*`; transiciones de `CHECKS` entre reposo, andar, salto (PATH), caída, agachar (aterrizaje) y muerte (`#30`).
  - Pantalla 1: Abu empieza en X=8, Y=40 con pared a la izquierda (andando hacia ella se gira, `MIRADA`=1, y pasa a reposo sin avanzar; saltando contra ella sigue el camino sin moverse en X). Andando a la derecha cae del borde en X=14 y **muere de la caída** al llegar a Y=96 (`CHECKS` `#30`); reaparece en (8,0) cayendo con una vida menos. La reaparición y la animación de muerte no pasan por `Update_Prota`: no están en las trazas.
  - `TECLADO0` no cambia nunca dentro de una llamada. Al acabar un salto `_PATH` se queda con el último camino (hay que copiarlo igual).
  - Falta en las trazas: cambio de pantalla (bit CAMBIO) y objetos; quedan fuera del prototipo.
- **Prota portado (paso 4 del plan, 5-dic):** `md/src/prota.c/.h`, sin SGDK. Port de `Update_Prota`, `Haz_Camino`, `Estado_*`, `Puedo_Ir_*`, `Lee_Durezas`, `Siguiente_Sprite` y `Ajusta_Sprite` con la misma estructura: una función por etiqueta. Los saltos entre rutinas (`JP salir2_UP` desde una rutina llamada, `JP inicio_UP` desde `Siguiente_Sprite_EA`) se reproducen como llamada + return.
  - `py -3.11 tools/export_md_prota.py` → `md/src/prota_data.c/.h` (tablas `PATH_SALTO_*` leídas de la memoria del original, fuera de git) y `ref/out/trazas/trazas.txt`.
  - `md\tests\run.bat` → `test_prota`: **996 de 996 pasos idénticos al original** (todas las trazas), más pruebas sueltas de `Lee_Durezas`, del semáforo y de `Ajusta_Sprite`; esta última no la ejercita ninguna traza porque en la pantalla 1 todo va de 8 en 8. Comprobado que la prueba detecta errores metidos a propósito.
  - **Ritmo:** el original llama a `Update_Prota` una vez por cuadro (`myInt0`) y `Pas_Interrupcion` sube 1 por cuadro (`myInt5`): un paso del prota cada 3 cuadros (16,7 por segundo). En las trazas los pasos van cada ~3,3 «fotogramas» del emulador porque este no va al ciclo, pero `Pas_Interrupcion` sube exactamente 3 por paso.
  - Fallo del original que se respeta: al aterrizar, `CALL NZ,Toca_FX` (SND_SUELO) no llama nunca, porque la bandera Z viene del `BIT CHECK_AGACHAR` anterior. El sonido de aterrizar no suena.
  - `ProtaMundo` lleva las variables globales del original (`TECLADO0`, `Pas_Interrupcion`, semáforo, navegación, `MAPA_DUREZAS`…). `mundo.fx` = último efecto pedido; `mundo.tablas` cuenta los `salir2_UP` (en el original marcan el sprite para redibujar).
- **ROM 2 (paso 5 del plan, 5-dic):** `md/src/main.c` con Abu moviéndose sobre la pantalla 1 (`prota.c`). **Probada en consola: visto bueno de Jaime el 5-dic («se ve perfecto»).**
  - `py -3.11 tools/export_md_abu.py` → `md/src/abu_data.c/.h` (fuera de git): 23 frames por lado (16×16, 4 tiles en orden de columnas, PAL1 con tinta i = índice i y la 0 transparente), las 8 animaciones (frame por `_SPR_A`) y las paletas de `TINTAS_BLANCO`, `TINTAS_NEGRO` y `TINTAS_JUEGO4..0` para PAL0 (con el cambio 0/15) y PAL1. Vista previa en `ref/out/md_previa/abu.png`.
  - Filas de los frames intercaladas: `Imprime_Sprite_Pantalla` pinta la fila 2k en la línea k y la 2k+1 en la k+8. Los de la izquierda están en `+OFFSET_SPRITES`. **Comprobado en el emulador: 214 de 214 dibujos de Abu iguales** (VRAM al volver de `Imprime_Sprite_Pantalla` contra el frame pintado con máscara sobre el fondo).
  - **Fallo del original que se respeta:** la tabla de `DSPR_PROTA_SALTAR_CVL` tiene 19 entradas pero el salto llega al frame 19. Ese frame lee la entrada siguiente, el primer frame del pájaro (`DSPR_PAJARO`). Solo se vería si el salto corto en diagonal dura 20 pasos sin aterrizar; en las trazas nunca pasa (máximo 14).
  - `export_md_room.py` escribe además `room_durezas` (`MAPA_DUREZAS` tal cual, lo que lee `prota.c`).
  - Mando → `TECLADO0`: B y arriba = salto largo, A y abajo = salto corto (se mantienen los del original mientras Jaime no diga otra cosa), izquierda/derecha. Start = pausa. Lógica a 50 Hz; en NTSC se salta un cuadro de cada 6.
  - Inicio como `Inicializa_Sprite` + `Bck_Sprite0`: (8,0), `DSPR_ANDAR`, cae hasta el suelo, 9 vidas, con el fadein del principio.
  - **Muerte** (`myInt2` + `Pinta_Pantalla`): `Rst_Sprite0`, una vida menos, tintas blancas unos 11 cuadros y fadein (negro, `JUEGO4..1`, `JUEGO`). Los cuadros por paso salen del emulador y son aproximados. Abu vuelve con `CHECKS` = 0. Sin vidas, de momento vuelven a ser 9 (el original va al final). Un cambio de pantalla sin muerte (caer por abajo a la pantalla 2) se trata igual, pero sin quitar vida, hasta que haya cambio de pantalla.
  - BlastEm: Abu quieto en la cornisa en el mismo sitio y con el mismo frame que el original. Con `TEST_PAD` se ve andar, saltar, morir y el fundido.
- **ROM 3: marcador fijo (paso 6, 5-dic):** `py -3.11 tools/export_md_marcador.py` → `md/src/marcador_data.c/.h` (fuera de git). El marcador del original es una imagen de 128×64 px de modo 0 en `#4000` (logo, icono de Abu con «× n», rollo de papiro para los objetos); doblado de ancho son 32×8 tiles de MD exactos. 204 tiles (los 10 primeros, los dígitos 0-9), **PAL2 propia** (las tintas del marcador son `TINTAS_JUEGO` y no se tocan en los fundidos ni en el blanco de la muerte; `export_md_marcador.py` lo comprueba) y comprobado pixel a pixel contra el emulador.
  - `main.c`: plano A desde la fila de tiles 18 (la zona de juego ocupa 2-17); las vidas son un tile en la casilla (fila 1, columna 5), con el dígito `vidas` (`imprime_vidas`: tile `vidas + CORRECTOR_NUMEROS` del juego 2). Se reescribe solo si cambian.
  - BlastEm: marcador igual que el del original y las vidas bajan (9 → 5 tras varias muertes). **Probada en consola: visto bueno de Jaime el 5-dic («perfecto»).**
  - Sin hacer: objetos en el rollo (rollo vacío) y el parpadeo/sonido de la muerte.
- **Modo CPC / modo MD (5-dic, decidido por Jaime tras comparar colores en consola):** en `main.c`, **botón C** alterna (`-DTEST_MODO_MD` arranca en MD; por defecto, CPC). **Enviada a la consola; sin commit hasta el visto bueno.**
  - **Modo CPC (modo 1):** colores del CPC tal cual y la cruceta arriba/abajo también salta (largo/corto), como el original.
  - **Modo MD (modo 2):** paleta suavizada (cada color 75 % propio y 25 % gris, también sprites y marcador; `suaviza`/`palEstilo`, calculado en ejecución sobre las paletas exportadas) y solo saltan los botones (B largo, A corto).
  - **Descartado por Jaime:** el sombreado de la mitad baja de la sala (escalón visible). Quitado del código.
  - Comprobado en BlastEm: arriba pulsado, en MD Abu no salta y en CPC sí; colores distintos en cada modo.
  - **Indicador de modo (5-dic):** «modo cpc» / «modo md» con la tipografía del juego (tiles de letra del juego 2, tile = código − 14; exportadas por `export_md_marcador.py`: M, O, D, C, P y el espacio), en la fila de tiles 26 (justo bajo el marcador, en el borde de abajo, centrado en la columna 12), con PAL2.
  - **Recuerda el modo:** SRAM del cartucho (la cabecera ya trae «RA»): marca `PRF1` + modo + complemento, a partir del byte 0. Se guarda al pulsar C. **No se ha podido comprobar en BlastEm** (al cerrarlo a la fuerza no guarda SRAM): comprobar en la consola, apagando después de volver al menú de la EverDrive con reset. **Probado en consola: funciona (visto bueno de Jaime el 5-dic), incluido recordar el modo al apagar.**
- **Cambio de pantalla (5-dic):** `export_md_room.py` exporta por defecto las pantallas **1, 2, 3, 5, 6, 7** (conectadas; sin los puzles al azar 4, 8, 9, 11), 136 tiles. Las salidas a pantallas no exportadas quedan en 255 (pared). `main.c` sigue `Pinta_Pantalla`: con `CHECK_CAMBIO` (lo pone `Update_Prota`, ya con la X/Y de entrada) hace fadeout (`TINTAS_JUEGO1..4` y negro), pinta la sala nueva, cambia durezas y salidas, `Bck_Sprite0` (la posición de entrada pasa a ser la de reaparición), quita `CHECK_CAMBIO` y hace fadein. Las demás CHECKS (caer, andar) se mantienen; la muerte repinta la sala actual.
  - Probado en BlastEm: 1→2 (por abajo) y 5→6 (por la derecha), con Abu entrando por el lado correcto. La simulación en PC (`prota.c` + datos reales) confirma 1→2, 2→3, 5→6, 6→7 y vuelta.
  - **Ruta de 1 a 2 desde el inicio** (búsqueda en anchura sobre `prota.c`; un paso = 3 cuadros): andar a la derecha unos 5 pasos, **B+derecha** (salto largo hasta la plataforma de arriba), soltar y caer, **derecha** 4 pasos y **A+derecha** (salto corto), unos 5 pasos más y otro **A+derecha**, y dejarse caer por la derecha: sale por abajo a la pantalla 2.
  - Opciones de prueba nuevas: `-DTEST_SALA=n -DTEST_X=n -DTEST_Y=n` (empezar en la pantalla n del original, X en bytes, Y en líneas; ver `test.h`).
  - **Probado en consola: visto bueno de Jaime el 5-dic.** Falta: más pantallas (con los puzles al azar y las 34/38), objetos, enemigos y el cambio de zona.
- **Zona 1 completa (5-dic tarde, `8948d03`):** `export_md_room.py` exporta por defecto las pantallas **1 a 13** (la zona 1, conectada por los bordes), 141 tiles. Probado en consola con visto bueno de Jaime.
  - **Puzles al azar** (pantallas 4, 8, 9, 11): `Inicializa_tramas_aleatorias` (llamada al empezar la partida, `H Ppal.asm`) elige con `Pas_Interrupcion & 3` uno de 4 bloques de datos (`sig_ibm_data`, `sig0_`, `sig1_`, `sig2_`: 1→sig, 2→sig0, 3→sig1, 0→sig2) y copia 36 bytes sobre `dstile_pantalla4`…: los 4 primeros punteros son los supertiles de color (`dstile_t1..t4`) de las pantallas 4, 8, 9 y 11; el resto son objetos y statics de otras salas (para más adelante). `profa_pantallas.py` (`DATOS_AZAR`, `puntero_azar`, `pinta_pantalla(..., variante=)`) los lee de la memoria del original.
  - Cada pantalla de puzle se exporta 4 veces (`room_variante`; 255 = sin puzle). El exportador comprueba que la variante que dejó el arranque del original en memoria es una de las 4 (sale la 1). Vistas previas `pantallaNN_vV.png`.
  - `main.c`: `variante` se fija en el cuadro de la **primera pulsación del mando** (`vtimer & 3`), como el original con la pulsación de empezar en el menú; sortear al arrancar daría casi siempre lo mismo (desde el reset el código tarda lo mismo). `roomBusca`/`roomIndice` cogen la copia de la variante. `-DTEST_VARIANTE=n` la fija.
- **God mode (6-dic):** también hace que los enemigos no maten (`main.c`, el choque se sigue calculando para activar piedras).
- **Modo desarrollo (5-dic tarde, `b75f087`, pedido por Jaime):** probado en consola con visto bueno.
  - **START mantenido 3 s** (150 cuadros PAL / 180 NTSC) lo activa o lo quita. Con START pulsado el juego se para; la pausa se hace **al soltar** START, salvo si se ha usado para el modo desarrollo o para cambiar de pantalla.
  - **God mode:** `mundo.invulnerable` (extra de la MD en `prota.h`): en `salir_PIADI` la dureza que mata no pone `CHECK_MUERTE` y frena como pared/suelo. Apagado, el port sigue igual que el original (996/996); `test_prota` tiene una prueba nueva (pinchos con y sin god mode). No hay más muertes que esa: la «muerte por caída» de las trazas eran pinchos.
  - **START + izquierda/derecha** (`devSalta`): pantalla exportada anterior/siguiente, dando la vuelta, sin fundido; Abu entra por arriba en la misma X, con CHECKS a 0 (cae). Puede quedar metido en una pared si arriba hay muro en esa X: saltar a otra pantalla.
  - **Indicador** (`devDraw`) en la fila 26 (la del modo CPC/MD): «DEV» en la columna 1 y «PANT nn» en la 24, con la tipografía del juego (PAL2) y los dígitos del marcador. Se actualiza también al cambiar de pantalla jugando.
  - `export_md_marcador.py`: `LETRAS = 'MODCP EVANT'`; los `LETRA_x` de `marcador_data.h` se generan de la lista (añadir letras = cambiar esa línea).
  - Pruebas: `-DTEST_DEV` (arranca en modo desarrollo) y `-DTEST_DEVSALTOS` (mando simulado: START+derecha una vez por segundo). Con `TEST_PAD=0x0080` (START fijo) sale el indicador pero la sala queda en negro: con START pulsado el fundido no avanza (normal).
- **Salas 1-54 (5-dic noche, `2912792`):** `export_md_room.py` exporta por defecto `PANTALLAS_JUEGO` = 1-54 menos 27-29 (intro) y 34/38 (medio tile); 334 tiles con los de los objetos. Para jugar solo se llega a la zona 1; el resto se ve con el modo desarrollo.
- **Objetos / statics (5-dic noche, `d8d59e9`, `6105241`, `d2c8d60`):** `md/src/objetos.c/.h` (sin SGDK) y `statics_data.c/.h` (generado por `export_md_room.py`, fuera de git).
  - Datos por sala: `ID, TIPO, X, Y, STILE (bit 15 espejo), CONS, TRIGGER, TAG`, máx. 5 (`STATIC0-4`). Estado en `obj.estado[66]` (1 = está). Durezas en RAM (`obj.durezas`, `mundo.durezas` apunta ahí). `tools/check_pantallas.py --objetos` compara las salas 1-13 con objetos contra el original (VRAM y durezas, idénticas); `ref/out/objetos_esperado.txt` es la referencia de `test_objetos`.
  - Llaves: `Prota_Toca_Objeto` (`objTocaObjeto`, con `CHECK_OBJETO` que pone `salir_PIADI`) y `Statics_collide` (excepciones de las salas 13 y 26). Marcador: dos huecos (fila 1, columnas 14 y 17, BG_A con PAL2); el segundo objeto pisa el hueco 1 como el original.
  - **Puertas:** `Objeto_Trama_Trigger` con `tabla_mov_objetos` (trama, llave, puerta, salaA, salaB). Misma pantalla (salaA = 0): `Scroll_Puerta` de STATIC1/2. Si no: `Pinta_Pantalla_SE(salaA)` y `(salaB)` (fundido, sala sin sprites, la puerta sube, vuelta) y `Bck_Sprite0`. Las puertas abiertas **vuelven a subir cada vez que se pinta su pantalla** (como el original).
  - `main.c`: `animPuerta` hace el scroll con tiles propios (`PUERTA_TILE`, hasta 64) creados en RAM desde `bgMap` (copia del plano B), una línea por paso, «terremoto» (hscroll −8 px con `d` impar) y 1,6 cuadros por paso (31 pasos en ~48 cuadros, medido). Bloquea el juego como el original (`cuadro()`, `fadeinBloq`/`fadeoutBloq`). Si la sala ya está encendida al terminar `cargaSala`, se salta el fundido (`finFundido`).
  - **Ojo:** en las primeras pruebas en BlastEm la puerta de la sala 8 subía y volvía a verse entera; no se encontró la causa y con compilación limpia no se repitió (9 de 9) ni en consola. Si reaparece, mirar ahí.
  - Prueba: `-DTEST_LLAVES` (llaves de la zona 1 cogidas). Sala 8: `-DTEST_LLAVES -DTEST_SALA=8 -DTEST_X=56 -DTEST_Y=64 -DTEST_PAD=0x0001` (Abu salta bajo la trama). Sala 4: `-DTEST_SALA=4 -DTEST_X=12 -DTEST_Y=104 -DTEST_PAD=0x0004`. **Ejecutar `limpia.bat` al cambiar los -D**, y en PowerShell `& .\limpia.bat` (con `cmd /c` no se encuentra).
- **Piedras que se deshacen (5-dic noche, `fbedede`):** `md/src/malos.c/.h` (SPRITE1-6, reparto de interrupciones: SPRITE1-3 con `Pas_Interrupcion` impar, 4-6 con par; `rectangles_collide`) y `tools/export_md_malos.py` → `malos_data.c/.h` (220 enemigos; piedras en las salas 1, 6, 13, 14, 22, 31; dibujos comprobados 145/145 en el emulador). `tools/trace_piedra.py` graba dos trazas del original; `test_malos` las reproduce sin diferencias.
- PC: `md\tests\run.bat` (desde PowerShell `& .\run.bat`): test_logic, test_prota 996/996, test_objetos 68/68, test_malos 15/15.
- **Repo privado:** https://github.com/kapi21/profa-md (creado el 5-dic, `master`, sin ROMs, discos ni datos extraídos; `.gitignore` cubre `games/`, `images/`, `*.dsk`, `*.lnk`). El código del port deriva de un original sin licencia: repo privado, sin distribuir la ROM.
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
- `md/`: el port en SGDK (`src/main.c`, `prota.c`, `objetos.c`, `malos.c`; datos `*_data.c` generados por `tools/export_md_*.py`).
- `tools/`: herramientas propias en Python/PowerShell.
- `ROADMAP.md`: plan por fases.
