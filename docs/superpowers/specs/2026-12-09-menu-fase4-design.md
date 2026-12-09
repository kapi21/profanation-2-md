# Menú, fase 4: el final y «ver final»

Fecha: 9-dic-2026. Fases del menú: ver `2026-12-06-menu-fase1-design.md`. Spec operativa: `CURSOR_TAREA.md`.

## Qué y para qué
Sustituir el final provisional («END») por la secuencia del original (`Final_Trigger`), el fin sin vidas por el `OUTTRO`, y añadir «ver final» en el título (desbloqueable al pasarse el juego, marca en SRAM).

## Fuera de esta fase
Partida completa de principio a fin; zonas 2-4 jugadas de verdad; extras de MODO MD en el final.

## Decidido (CURSOR_TAREA / mismo patrón que la intro)
- Guion sin SGDK (`final.c`) + pintado SGDK (`final_md.c`); pruebas en PC.
- Textos ES/EN del original; sala 55 exportada.
- Marca «final visto» en SRAM (bytes libres 6-7 o 12-15), escrita al terminar el final real, no al verlo repetido.
- «Ver final» solo aparece si la marca existe; en modo repetido, START sale.
- Sin commit/push hasta visto bueno en consola.

## Secuencia Final_Trigger (H Statics.asm)
1. Borra buffer de objetos; Abu quieto (`Update_Nulo`).
2. Terremoto; `Scroll_Ending` con `Texto_End1`.
3. Terremoto; `Pinta_Camelot_Phantis` (PHANTIS); espera; `Texto_End2` y `Texto_End21` en BC `#0800`.
4. `Scroll_Ending` con `Texto_End5`; terremoto; CAMELOT; `Texto_End6` en `#0818`.
5. Terremoto; pantalla 55; `Texto_End7` y `Texto_End8` («GAME OVER»); fundido.
6. Espera tecla → menú.

## OUTTRO (H Intro.asm)
Fundido salida → marcador negro → fundido entrada → `scroll_outtro` (`Texto_Outtro10`…15) → fundido → `Texto_Outtro2` («GAME OVER») → espera → menú. Se alcanza sin vidas o con ESC/salir.

## Enfoque
El mismo que la fase 3: módulo de lógica a 50 Hz con tests PC; SGDK solo pinta y lee mando.
