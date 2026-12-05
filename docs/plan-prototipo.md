# Plan: prototipo 1 (primera pantalla del templo en Mega Drive)

_Aprobado por Jaime el 2026-12-05. Pasos 1 a 6 hechos (prototipo 1 completo) (ver HANDOFF)._

**Objetivo:** una ROM que se carga en la EverDrive y muestra la primera pantalla del templo (`pantalla1_zona1`) con sus colores, con Abu andando, cayendo y saltando (corto y largo) como en el original, con los controles decididos (HANDOFF).

**Fuera del prototipo:** enemigos, objetos, puertas, otras pantallas y cambio de pantalla, sonido, mapa (C), intro y menú. El marcador solo como imagen fija si sale barato.

## Lo que sabemos del original
- **Zona de juego:** 32×16 tiles de 4×8 píxeles de modo 0 (2 bytes × 8 líneas = 16 bytes). Son 128×128 píxeles de modo 0, que en pantalla son 256×128 porque el píxel de modo 0 es doble de ancho. Hay 2 juegos de 256 tiles (`tiles-abu-z1/z3.bmp.bin`, 4 KB cada uno).
- **Pantallas:** `Pant/*.txt` es una lista de supertiles, cada uno con sus posiciones `x,y` (en píxeles «anchos»: x/8 = columna, y/8 = fila). El bit 7 de `y` cierra la lista de ese supertile y el bit 7 del tipo cambia algo (¿juego de tiles?).
- **Supertiles:** `dstile_NN` en `H Data.asm`. Un byte de tamaño (`%0100 0010` = 4×2 tiles) y luego los números de tile. Las durezas son de 2 bits por tile y las calcula `Pinta_Pantalla` en `MAPA_DUREZAS`. Los detalles se confirman leyendo `Pinta_Pantalla`.
- **Abu:** sprites de 4 bytes × 16 líneas (8×16 píxeles de modo 0, que en la MD son 16×16). Frames: parado 4, corriendo 8, saltando 7, aterrizando 2, cayendo 1 y muerte 3, a izquierda y derecha. La tinta 0 es transparente (máscaras generadas).
- **Física:**
  - Por tablas `PATH_SALTO_*` (L/R/U/D por paso) y gravedad 8.
  - El prota solo se actualiza cuando `SEMAFORO_SPR_INT_PROTA` (contado por las interrupciones) llega a `DIFICULTAD` (2).
  - Medido en el emulador: un paso cada ~3 fotogramas. Andando avanza 1 byte de X por paso (4 píxeles de MD). Salto largo: sube 32 líneas. Salto corto: sube 16.
- **Tintas de la zona 1:** `TINTAS_JUEGO` (16 tintas + borde; la 0 es negro). El marcador tiene sus propias tintas.

## Decisiones propuestas
1. **H32 (256×224).** Los 128 píxeles de modo 0, doblados, dan 256: la zona de juego cabe entera sin recortar ni escalar. Juego (128 líneas) + marcador (64) = 192 líneas, centradas con 16 de borde arriba y abajo. **Un tile del CPC doblado de ancho = un tile de MD de 8×8 exacto**, sin conversión.
2. **Paletas:** PAL0 = tintas del juego de la zona (tiles); PAL1 = las mismas para sprites (índice 0 transparente); PAL2 = marcador; PAL3 libre (enemigos más adelante). Colores del CPC (0/128/255) llevados al nivel de MD más cercano (como `mdgfx.snap_md` de OPA).
3. **Planos:** plano B = pantalla de juego; plano A = marcador (más adelante, el mapa). Sprites por SGDK.
4. **Ritmo:** lógica a 50 pasos/s en PAL y NTSC (como OPA). El prota sigue el mismo semáforo que el original: se cuentan 6 «interrupciones» por paso y se actualiza al llegar a `DIFICULTAD`.
5. **Controles:** el mando se traduce a los bits de `TECLADO0` del original (A = abajo/salto corto, B = arriba/salto largo, cruceta = cursores). Así la lógica portada no cambia.

## Pasos (cada uno se cierra con visto bueno; commit solo con OK)
1. ✅ **Conversor de la pantalla (solo PC).** 55/55 pantallas idénticas al original; pantalla 1 exportada. `tools/export_md_room.py`: tiles + supertiles + `pantalla1_zona1` → mapa de tiles, durezas y paleta. Escribe `md/res`/`md/src/*_data.c` (fuera de git).
   - **Prueba:** pintar en PC la pantalla desde los datos convertidos y compararla píxel a píxel con la VRAM `#C000` del emulador justo después de `Pinta_Pantalla` (punto de parada, antes de los sprites). Las durezas, contra `MAPA_DUREZAS` del emulador.
2. ✅ **ROM 1: la pantalla fija.** Visto bueno en consola el 5-dic. Plano B en H32 con PAL0. Captura en BlastEm comparada con la del emulador → **primera ROM a la EverDrive**.
3. ✅ **Trazas de referencia del prota.** 13 secuencias, ~950 pasos de `Update_Prota` (entrada/salida). `tools/trace_prota.py`: secuencias de teclas en el emulador (andar, caer, salto corto y largo, a los dos lados, contra paredes) → X, Y, estado y frame de animación en cada paso. Se guardan fuera de git.
4. ✅ **Módulo `md/src/prota.c` sin SGDK** (996/996 pasos iguales al original). (`HOST_TEST`): port de `Update_Prota`, `Puedo_Ir_*`, `Estado_*` y las tablas de salto. **Prueba en PC:** reproduce las trazas del paso 3 paso a paso.
5. ✅ **ROM 2: Abu se mueve.** Visto bueno en consola el 5-dic. Sprite exportado (`tools/export_md_abu.py`), mando → `TECLADO0`, prueba con `TEST_PAD` en BlastEm y luego en consola. Start = pausa.
6. ✅ Marcador fijo en el plano A con PAL2 (vidas incluidas). Visto bueno en consola el 5-dic.

## Riesgos
- **El emulador de Python no va al ciclo** (sin esperas de memoria del CPC). El ritmo «un paso cada ~3 fotogramas» lo marcan las interrupciones, así que debería valer, pero hay que confirmarlo con WinAPE o con un vídeo del original. Por eso las pruebas comparan **por pasos del prota**, no por fotogramas.
- **Formato exacto de las pantallas** (los bits 7 de tipo y `y`): se confirma leyendo `Pinta_Pantalla` y con la comparación del paso 1.
- **Colores:** 128 → nivel de MD (146 o 109). Mirarlo en consola en el paso 2.

## Pendiente de decidir (Jaime)
- (Resuelto 5-dic) Arriba/abajo: dos modos con el botón C; en modo CPC saltan, en modo MD no.
