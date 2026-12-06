# Menú, fase 1: presentación, título, opciones y SRAM (diseño)

_6-dic-2026. Pedido por Jaime: un menú «parecido a OPA». Fases acordadas: 1) presentación + título + opciones + SRAM (este documento), 2) pausa con mapa y «salir al menú», 3) intro (salas 27-29), 4) final de verdad con «ver final» desbloqueable._

## Para qué
Hoy la ROM arranca directamente en la partida y el modo CPC/MD va en el botón C. Jaime quiere que el port tenga la presentación y los menús de OPA (su otro port de 4MHz a la MD), con la tipografía de Profanation 2, opciones guardadas y extras de Mega Drive en el MODO MD.

## Objetivos
1. **Presentación al encender** (siempre, como OPA): dos pantallas con fundido, ~3 s cada una. 1) logo KAP + «PRESENTA»; 2) «UN JUEGO DE» + logo de 4MHz. Textos con la **tipografía de Profanation 2** (no la de OPA). A/B/C pasa a la siguiente, START salta las dos.
2. **Título = menú del original con cursor:** la sala 0 (`PANTALLA_MENU`) pintada como en el original (con sus 3 enemigos animados, sin Abu, sin el sonido de la gota), el marcador con tintas negras (`TINTAS_NEGRO` en el marcador, como `inicio_menu_sm`) y los créditos del original desplazándose por el marcador (`Scroll_Texto` con `Texto_Marcador`, A = 31). En vez de «1. INTRO / 2. MÚSICA / 3. JUGAR», una lista con cursor en las mismas filas del original (Y = #58, #68, #78, X = #58; se añaden filas si hacen falta): **JUGAR / OPCIONES / VER INTRO**. VER INTRO solo aparece cuando exista la intro (fase 3); hasta entonces la lista es JUGAR / OPCIONES. Música del menú (`SNG_MENU`, `Pro2-Menu.bin`).
3. **Elegir zona al jugar** (`nuevo_menu` del original): si hay zonas liberadas, TEMPLO / SELVA / HIELO / FUEGO (solo las abiertas), con el mismo cursor. Se empieza en la sala y posición que da el original para cada zona.
4. **Opciones** (pantalla propia, mismo fondo que el título): idioma (inglés / español: los textos de `H DataSup.asm` en los dos), volumen de música (0-7), volumen de efectos (0-7), botones (A corto + B largo / A largo + B corto), cruceta arriba/abajo salta (sí/no; hoy es parte del modo CPC), colores (CPC / suavizados), MODO MD (sí/no), volver. B también vuelve.
5. **El botón C deja de cambiar el modo en la partida** (lo hacen las opciones) y queda libre para el mapa (fase 2).
6. **SRAM:** opciones y zonas liberadas (extra MD: el original las pierde al apagar). Sustituye el bloque actual `PRF1` (modo en el byte 4): al leer un `PRF1` viejo se respeta su modo como colores + cruceta.
7. **Bucle completo:** presentación → título → (opciones ↔ título) → partida. El final provisional (`finalProvisional`) y quedarse sin vidas vuelven al título en vez de `SYS_hardReset` / 9 vidas otra vez. (Salir al menú desde la pausa es la fase 2.)
8. **MODO MD en el menú:** fundidos con ondulación (scroll horizontal por líneas, como `waveFx` de OPA) al entrar y salir de opciones, y un brillo que recorre el logo PROFANATION 2 del marcador cada pocos segundos (modo brillo del VDP con sprites recortados a la silueta, como `titlefx.c` de OPA).

## No objetivos (fase 1)
- Prueba de sonido y créditos propios (Jaime: no hacen falta).
- Pausa nueva, mapa, intro y final (fases 2-4).
- Francés u otros idiomas (el original solo trae inglés y español).

## Antiobjetivos
- Nada que cambie la partida: `test_prota` 996/996 y los demás tests igual.
- No repetir lo que no gustó en OPA: barra iluminada en las opciones, contorno suavizado de sprites.
- Sin parpadeos al mover el cursor (OPA: redibujar solo las líneas que cambian).

## Restricciones
- SGDK 2.11, H32, mismo reparto de planos que la partida (juego en plano B filas 2-17, marcador en plano A desde la fila 18).
- **VRAM:** en la partida quedan ~60 tiles libres. El menú no está a la vez que la partida: sus tiles (sala 0, letras, logos) pueden ir encima de los de la partida y la partida recarga los suyos al empezar.
- **ROM:** la música del menú son ~38 KB; la ROM pasará de 256 a 384 KB (SGDK lo redondea solo; `fix_rom_header.py` ya se adapta).
- Tipografía: la del marcador del juego 2 (tile = código − 14, `CORRECTOR_TEXTO`). Tiene letras de un solo tipo, mayúsculas de dibujo solo para A, E, P, R, S (`T_MA`…), á ó ú, ñ, dígitos, punto, coma, guion, ¡ ? y espacio. Los textos se escriben con lo que hay (como hace el original).
- Logos KAP y 4MHz: de `OPA_SMS/KAP_LOGO` y `OPA_SMS/4MHz-PressKit` (solo lectura), como `OPA_SMS/tools/export_md_splash.py`; datos generados fuera de git.
- Método del proyecto: módulos sin SGDK con pruebas en PC donde haya lógica (estado de opciones, SRAM, cursor), un cambio cada vez, probado en consola y con visto bueno de Jaime antes de cada commit.

## Enfoques
1. **Módulo de menús nuevo modelado en OPA (elegido).** `menus.c` (presentación, título, opciones, elegir zona) + `opciones.c` sin SGDK (estado, valores por defecto, SRAM en bytes) + exportadores Python. Se copia el *esquema* de OPA (listas `opItems`, redibujo por línea, `fadeFx`), no su código tal cual, porque las pantallas, la tipografía y el reparto de VRAM son otros.
2. **Copiar `menus.c` de OPA y adaptarlo.** Más rápido al principio, pero arrastra pantallas (récord, créditos, informe, FM LAB) e idiomas que aquí no existen; habría que quitar más de lo que se aprovecha.
3. **Solo el menú del original con teclas → botones.** Lo más fiel y lo más corto, pero no es lo que pidió Jaime (opciones, presentación, MODO MD).

Jaime eligió el estilo OPA; el enfoque 1 es el que lo da sin arrastrar lo que no hace falta.

## Lo que decidió Jaime
- Presentación: logo KAP «presenta» / «un juego de» logo 4MHz, con la tipografía de Profanation 2.
- Opciones: idioma, volumen de música y de efectos, botones (cambiar salto corto y largo), MODO MD con efectos en el menú y más extras de MD.
- Sin prueba de sonido ni créditos.
- Orden de fases: 1) esto, 2) pausa con mapa y salir al menú, 3) intro, 4) final con «ver final».
- **MODO MD en la fase 1: solo el menú** (ondulación en los fundidos y brillo del logo). Los extras dentro de la partida van después, uno a uno y probados en consola.

## Llamadas mías (para que Jaime las revise)
- Idioma por defecto: **español**.
- El modo CPC/MD actual se parte en dos opciones (colores y cruceta) porque ya son dos cosas distintas en el código; por defecto, colores CPC y cruceta sí (= el modo CPC de hoy, igual que el original).
- MODO MD por defecto: **no** (como OPA).
- Zonas liberadas guardadas en la SRAM.
- Estilo del cursor: el texto elegido con la mayúscula/flecha que permita la tipografía; se concretará con una captura en BlastEm antes de la consola.
- Música del menú en FM con el mismo exportador (`export_md_sound.py`, `SNG_MENU` con base detectada) y los mismos niveles que la partida.

## Aclaraciones tras la revisión
- **Idioma:** cambia todos los textos del port: menú, opciones, presentación («PRESENTA» / «PRESENTS», «UN JUEGO DE» / «A GAME BY») y los del original de `H DataSup.asm`. La tipografía tiene todas las letras (en un solo tipo de dibujo), así que el inglés se puede escribir. (Llamada mía.)
- **Zonas liberadas:** `Zonas_Liberadas` del original, que cambian al resolver los puzles que abren zona (p. ej. `zonas_liberadas |= 7` del puzle 3). Se guardan en la SRAM en cuanto cambian; quedarse sin vidas no las borra.
- **Botones:** por defecto «A corto + B largo», lo de hoy (B y arriba = largo, A y abajo = corto). La otra opción intercambia A y B; la cruceta, si está activa, sigue arriba = largo, abajo = corto.
- **Volumen:** 7 = el nivel actual de `sound.c` (con `MUSICA_MAS` y `fxMas`); cada paso baja ~3 dB (TL +4), como OPA. Por defecto, 7.
- **Colores suavizados:** exactamente la mezcla actual (75 % color propio, 25 % gris, `suaviza`/`palEstilo`).

## Lo que queda al constructor
- Tiempos exactos de fundidos y del desplazamiento del texto (medir en el emulador del original, como el resto).
- Reparto concreto de VRAM del menú y del brillo.
- Nombres de funciones y de modos de prueba (`TEST_MENU`, `TEST_OPCIONES`…; los builds de prueba que van a la partida se saltan el menú).
