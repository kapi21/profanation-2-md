# ROADMAP - Profanation 2 MD

Método del kit (`KAPITOSTES-KIT\LECCIONES.md`): el ASM del original manda; módulos sin SGDK con pruebas en PC; un cambio cada vez; prueba en consola y visto bueno de Jaime antes de cada commit.

## 0. Base (hecho el 5-dic-2026)
- [x] Plantilla SGDK, git local, `.gitignore`
- [x] Referencia del original con rasm (`tools/build_ref.py`) y ejecución en un Z80 emulado (`tools/ref_emu.py`)
- [x] `arkos.py` de OPA comprobado con la música del menú (86 % de fotogramas idénticos)
- [ ] Comparar la referencia de rasm con lo que ensambla WinAPE
- [x] Primer commit (`0e7a3d2`)

## 1. Referencia completa
- [x] Afinar `ref_emu.py`: juego + marcador compuestos (render lógico por interrupciones) y teclas para llegar al menú y jugar
- [x] Música de la partida en `check_arkos.py` (canal A coincide; B/C con efectos)
- [x] Grabar referencias del original por fotograma: hecho por partes con `trace_prota.py` (996 pasos), `trace_malos.py` (46 salas), `trace_choque.py` (46 salas) y `trace_cambio.py` (51 salas, 84 casos). Los objetos y los puzles se comprueban jugando en consola con el modo dev (decidido el 9-dic)
- [ ] Explicar los fotogramas sueltos de `check_arkos.py` (byte bajo del tono) y comprobar los efectos (canales B/C en partida)

## 2. Prototipo 1 (hecho el 5-dic-2026, ver docs/notas/plan-prototipo.md)
- [x] Conversor de pantallas: 55 de 55 idénticas al original (`tools/profa_pantallas.py`, `check_pantallas.py`)
- [x] ROM 1: pantalla fija en H32, probada en consola
- [x] Trazas de referencia del prota (13 secuencias, ~1.000 pasos) y port `md/src/prota.c` sin SGDK con pruebas en PC (996/996)
- [x] ROM 2: Abu moviéndose (sprites 214/214 iguales), muerte con tintas blancas y fadein
- [x] ROM 3: marcador fijo con las vidas (PAL2 propia)
- [x] Modo CPC / modo MD (botón C): controles y paleta suavizada, indicador con la tipografía del juego, recordado en SRAM
- [x] Cambio de pantalla entre 6 salas conectadas (1, 2, 3, 5, 6, 7)
- [x] Repo privado https://github.com/kapi21/profanation-2-md

## 3. Extracción de datos (tools/ → md/src/*_data.c, fuera de git)
- [x] Tiles (2 juegos de 4 KB) y supertiles, pantallas con navegación y durezas (`export_md_room.py`), frames de Abu y paletas (`export_md_abu.py`), marcador y letras (`export_md_marcador.py`)
- [x] Zona 1 completa (pantallas 1-13) con los puzles de colores al azar de las 4, 8, 9 y 11 (5-dic-2026, `8948d03`)
- [x] Pantallas 1-54 exportadas (menos la intro 27-29) (5-dic-2026, `2912792`)
- [x] Pantallas **34 y 38** (supertiles a medio tile: desplazar 4 px o tiles mixtos)
- [x] Objetos de la zona 1 (`statics_data.c`, comprobados contra el original) y la piedra que se deshace (`malos_data.c`)
- [x] Resto de enemigos de `H Malos.asm` y objetos de las demás zonas (salas 1-54, 6-dic)
- [x] Sprites del resto: todos los enemigos portados con sus gráficos (`malos_data` solo deja `UPD_NADA` en `TIPO_NULO`) y Abu (214/214 dibujos). Las máscaras son la tinta 0 transparente. **No hay paletas por zona:** `TINTAS_JUEGO` es la única del juego y `TINTAS_JUEGO1-4` son el fundido (HANDOFF)
- [x] Tipografía del juego entera (51 glifos) y textos en inglés y castellano (`textos.c`, 7-dic)
- [x] Música y efectos: AY → FM con el método de OPA (partida 6-dic, menú 7-dic)

## 4. Motor en SGDK
- [x] H32 y 50 pasos/s (como OPA); pintado de pantallas y durezas; prota y cambio de pantalla; marcador con vidas; pausa (Start)
- [x] Objetos de la zona 1: llaves al marcador, tramas y puertas (misma pantalla y escena con otra) (5-dic-2026, `d8d59e9`, `6105241`, `d2c8d60`)
- [x] Primer enemigo: piedras que se deshacen, con el reparto de interrupciones del original (5-dic-2026, `fbedede`)
- [x] Puzle de la pantalla 13 y cambio de zona a la 14; puzles 2 (sala 26) y 3 (sala 39) (6-dic)
- [x] Resto de enemigos y trampas por tipo (`H Malos.asm`), teletransportes (objetos 34/35) (6-dic)
- [x] Enemigos de `muere_por_puzzle` (SPRITE2/3/5 reciben `CHECK_ACTIVAR`, `malosActivaPuzzle13`)
- [x] **Enemigos de las zonas 2-4 comparados con el original (9-dic, `1317790`):** `test_malos` con trazas de 46 salas (1-25 y 30-52 con enemigos), 0 diferencias, comprobado que detecta errores. Solo mide el movimiento con Abu parado
- [x] **Colisiones Abu ↔ enemigos comparadas con el original (9-dic):** `test_choque` en las 46 salas, 500 fotogramas, rejilla y bordes de cada enemigo, excepción de la sala 13; 0 diferencias y detecta fallos metidos a propósito
- [x] **Cambios de pantalla comparados con el original (9-dic):** `test_cambio` en 51 salas, 84 casos cada una (saltos en diagonal, caídas, salidas a pared), sala de destino, X/Y y estado de Abu al entrar; 0 diferencias y las siete asignaciones de X/Y de entrada de `prota.c` detectadas con mutaciones. Quedan sin cubrir las salas 27-29 y 55
- [ ] Partida completa jugando en consola con el modo dev (zonas 2-4 recorridas, objetos y puzles). Hecho el 9-dic: cadena final (último objeto, puerta final, bombona) y final real jugando; la intro no vuelve a salir tras apagar o resetear
- [x] **Menú, fase 1 (7-dic, probado en consola, en `master`)**: presentación KAP/4MHz, título con cursor (sala 0), elegir zona, opciones (idioma, volúmenes, botones, cruceta, colores, MODO MD), SRAM `PRF2`, bucle título → partida
- [x] **Menú, fase 2 (8-dic, probado en consola, en `master`):** pausa con mapa de la zona (Start o C) y salir al menú
- [ ] Mapa, si se echa en falta: marcar llaves u objetos (tarea de Cursor preparada y aparcada el 9-dic: a Jaime no le convenció el diseño)
- [x] **Menú, fase 3 (8-dic, probado en consola, en `master`):** intro (salas 27-29), sola la primera vez y «ver intro»
- [x] Crédito de la versión de MD en el título y «MD» sobre el logo (título y marcador) (8-dic, `5c721ec`)
- [x] **Menú, fase 4 (9-dic, probado en consola, `9ec1355`):** final del original (`Final_Trigger`, sala 53 con la puerta abierta, textos sobre fondo negro), OUTTRO sin vidas / ESC y «ver final» desbloqueable (marca en SRAM)
- [x] Modo desarrollo (desde el 9-dic se desbloquea con un código en el título, verificado en consola el 9-dic; antes, START 3 s): god mode, número de pantalla y START+izq/der para cambiar de pantalla (5-dic-2026, `b75f087`)
- [x] Sonido de la partida (música y 8 efectos, 6-dic, `d0b8174`); música del menú y volúmenes en la fase 1 (7-dic)

- [x] Editor de efectos en la ROM de pruebas, muerte reforzada y niveles afinados en consola (7-dic, `164f44e`)
- [x] Easter egg (9-dic, probado en consola, `689249d`): el editor de efectos de sonido (`prueba_sonido.c`) se abre en el título con el código Konami (`codigo.c`), usa la tipografía del juego y START vuelve al título
- [x] **Auditoría de los efectos de sonido (9-dic, `docs/notas/auditoria-sonido.md`):** las 18 llamadas a `Toca_FX` del original contra el port; el port suena donde el original suena y calla donde el original no llega (aterrizar y la pieza mala del puzle 13). En los enemigos solo suenan la gota y la piedra al activarse: no falta ningún efecto
- [x] Nombre del port en la cabecera de la ROM (9-dic): «PROFANATION 2: ESCAPE FROM ABU SIMBEL» y «(C)KAP  2026.DEC», escritos por `tools/fix_rom_header.py` tras compilar (`md/src/boot/` está fuera de git); el checksum no cambia (0x16EF)
- [x] **Sonido en PSG (9-dic, visto bueno de Jaime en consola):** música y efectos por el PSG como el AY del original (suena «mucho más parecido al CPC»); FM disponible compilando con `-DMUSICA_FM` / `-DEFECTOS_FM`
- [x] **Modo desarrollo oculto (9-dic):** START 3 s fuera; se desbloquea en el título con un código de 12 pulsaciones (`codigo.c`)
- [x] **Pantalla de carga del CPC con el «MD» (9-dic, probada en consola, visto bueno de Jaime):** tercera pantalla de presentación, tras «un juego de 4MHz» y antes de la intro, siempre como las otras dos (fundido, 3 s, A/B/C pasa, START salta todas). Sale de `SCREEN.SCR` del disco original (Sad1942), a 40 columnas (H40) con los píxeles de modo 0 al doble de ancho, y el «MD» con las letras del logo sobre el hueco negro; `tools/export_md_splash.py`

## 5. Cierre
- [x] **Corregir la página de itch.io con lo nuevo** (9-dic): sonido en PSG, pantalla de carga, captura `carga.png`, descripciones ES/EN y `LEEME_itchio.md`. Pendiente solo repetir capturas si se quiere, y el permiso
- [x] **Ordenar el repo** (9-dic): `CURSOR_TAREA*.md` a `docs/cursor/` (local), `.gitignore` con `itchio/archivos/` (ahí hay una ROM de prueba), `.claude/`, `.superpowers/` y `docs/cursor/`; carpeta `out/` vacía fuera; ramas `easter-sfx` y `menu-fase4` borradas (ya fusionadas)
- [x] **Actualizar todo** (HANDOFF, ROADMAP, diario) **y hacer push** (9-dic). El README de GitHub sigue pendiente, junto con el permiso de 4MHz
- [x] **Permiso de 4MHz (11-dic-2026):** el juego es GPL; publicar respetando la licencia. Ilustración de Lorena Azpiri autorizada. El port va con GPL v3 (`LICENSE`)
- [x] **Publicación (11-dic-2026): itch.io y release `final` de GitHub publicadas, repo público:**
  - [x] Archivos para itch.io en `itchio/archivos/` (11-dic): ROM y zip del código (`tools/make_source_zip.py`, compila y da la misma ROM). Página publicada el 11-dic: https://kapitostes.itch.io/profanation-2-md Antes: página en borrador (Visibility: Draft) copiando el kit de `OPA_SMS\itchio` (`LEEME_itchio.md`, descripciones ES/EN, tagline, tags `sega-genesis`, `mega-drive`, `amstrad-cpc`…), portada 630×500, banner 960×300, 5-6 capturas de BlastEm, archivos (ROM; sin donaciones ni cobro, el juego es de 4MHz y LordFred), créditos y aviso de port no oficial
  - [x] README de GitHub hecho (11-dic, ES/EN como el de OPA, imágenes en `docs/img/`). Release `final` publicada el 11-dic. Era: ES/EN con insignias, carátula, capturas, controles, cómo cargarlo (EverDrive/emulador), cómo compilar, créditos a 4MHz y LordFred y a Alfonso Azpiri, licencia según lo que conteste 4MHz (el repo sigue privado hasta entonces)
  - [x] ~~Texto para 4MHz pidiendo autorización por escrito~~ (enviado el 9-dic, contestado el 11-dic): quién es Jaime (Kapitostes, port de OPA ya publicado con su visto bueno), qué es PROFA-MD, qué se pide (publicar gratis, sin ánimo de lucro, ROM + código), qué se compromete (créditos, sin cobrar, retirarlo si se pide), enlace al diario de desarrollo y vídeo; borrador en `docs/` y revisión de Jaime antes de enviar
- [ ] **Idea (5-dic-2026): cartucho recopilatorio OPA + PROFA.** Un proyecto aparte (carpeta nueva; no tocar `OPA_SMS`) con un menú inicial y cada juego como función de entrada (`opa_main`, `profa_main`), cambiando de juego con `SYS_hardReset()` y la elección en una variable que sobreviva al reinicio. Hay que renombrar lo que choque entre los dos proyectos; comparten driver MSU-MD, SRAM (cada uno con su marca) y la carga por USB. Cabe de sobra (OPA ~900 KB + PROFA ~128 KB, límite de 4 MB). **Derechos:** OPA es GPL v3 con visto bueno de 4MHz; PROFA también es GPL (confirmado por 4MHz el 11-dic): el conjunto iría bajo GPL v3. Hacerlo cuando PROFA sea jugable de principio a fin; sirve de argumento para el mensaje de permiso.
