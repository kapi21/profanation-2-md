# Editor de efectos — plan

> For agentic workers: use superpowers:executing-plans. Ejecución en esta sesión (Jaime dio paso).

**Goal:** retocar en la consola los 8 efectos (tono, duración, volumen, ruido, timbre) y guardarlos.
**Spec:** `docs/superpowers/specs/2026-12-07-editor-sfx-design.md`
**Architecture:** los datos no cambian; `sound.c` aplica al reproducir los ajustes que calcula `fxajuste.c` (sin SGDK).

## Global Constraints
- Con los ajustes de partida el sonido es idéntico al actual.
- TONO -12..+12; DURACION 50..200 de 25 en 25; VOLUMEN 0..7; RUIDO sí/no; TIMBRE 0..6, o «--» (255) en los del PSG.
- SRAM: bloque `SFX1` de 48 bytes en los bytes 32-79 (PRF2 ocupa 16-31).
- Commit solo tras el visto bueno de Jaime en consola.

## Review Focus
1. SRAM vacía o corrupta: valores de partida.
2. Tono extremo en notas muy agudas o graves: frecuencia dentro de rango, sin dar la vuelta.
3. Duración 50/200: no leer fuera de los datos; el efecto termina.
4. Bloque guardado cuyo timbre no cuadra con el efecto (FM/PSG): se rechaza.
5. Volumen del efecto 0 o general 0: mudo del todo.

## Task 1: `md/src/fxajuste.{c,h}` + `md/tests/test_fxajuste.c` (y su bloque en `run.bat`)
Produces: `FxAjuste {s8 tono; u8 dur, vol, ruido, timbre;}`, `fxaDefecto`, `fxaFm(fr, tono)`, `fxaPsg(n, tono)`,
`fxaCuadros(frames, dur)`, `fxaFuente(t, dur, frames)`, `fxaEscribe`, `fxaLee`.
- [ ] Pruebas primero (identidad en 0 y 100 %, octavas, límites, ida y vuelta, bloque corrupto) y ver que fallan.
- [ ] Implementar y verlas pasar.

## Task 2: `md/src/sound.c` / `sound.h`
Produces: `extern FxAjuste fxAjustes[FXA_NUM]`; `soundInit` pone los de partida.
- [ ] Aplicar ajustes a los canales FM de efectos y al efecto del PSG.

## Task 3: `md/src/main.c` y `md/src/prueba_sonido.c`
Produces: `void fxaCarga(void)`, `void fxaGuarda(void)` (SRAM, en main.c).
- [ ] Cargar tras `soundInit` (juego normal y pruebas).
- [ ] Pantalla del diseño.
- [ ] `run.bat`, compilar ROM normal y de pruebas, enviar la de pruebas a la consola.
