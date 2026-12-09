# Auditoría de sonido: catálogo de `Toca_FX`

Paso 1 de `docs/cursor/CURSOR_TAREA_6.md` (local). Una fila por cada llamada del original. Los números son los de `H Constantes.asm`: 1 salto, 2 muerte, 3 gota, 4 abrir, 5 plataforma (piedra), 6 coger, 7 selección, 8 suelo.

En los enemigos el original solo pide dos efectos: la gota (3) y la piedra al activarse (5). No hay otra llamada a `Toca_FX` desde `H Malos.asm`.

`Toca_FX` recibe el efecto en A (`H TecSoundOtros.asm:362`). En el port, la lógica escribe `mundo.fx` y `main.c:57` lo pasa a `fxPlay`.

| Original | Efecto | Cuándo suena en el original | Equivalente en el port | El port |
|---|---|---|---|---|
| `H Interrupciones.asm:328` | 2 muerte | Abu muere por un enemigo que mata, o ya trae `CHECK_MUERTE`. También con el truco de no morir (no resta vida, el efecto sí). | `md/src/main.c:561` (`empiezaMuerte`), al ver `CHECK_MUERTE` en `main.c:602` | lo reproduce |
| `H Malos.asm:229` `CALL NZ` | 3 gota | La gota termina la caída. No suena si la pantalla es la del menú (`CP PANTALLA_MENU` deja Z). | `md/src/malos.c:173` (`salaMalos != 0`) | lo reproduce |
| `H Malos.asm:294` | 5 plataforma | La piedra pasa de quieta a cayendo, en el cuadro en que Abu la activa. | `md/src/malos.c:87` | lo reproduce |
| `H Ppal.asm:235` (comentada) | 6 coger | Truco de la tecla 5. No está en el binario. | sin equivalente | no lo reproduce (tampoco el original) |
| `H Prota.asm:366` `CALL NZ` | 8 suelo | Al empezar el aterrizaje, si no estaba agachado. Z sale del `BIT CHECK_AGACHAR` de la línea 361, que aquí está a 0, así que `CALL NZ` no entra nunca. | sin llamada. El comentario está en `md/src/prota.c:167` | no lo reproduce, y el original tampoco llega a ejecutarlo |
| `H Prota.asm:435` | 1 salto | Empieza el salto diagonal largo (derecha o izquierda). | `md/src/prota.c:202`, macro `Estado_Saltar_Lado` en la 204 | lo reproduce |
| `H Prota.asm:447` | 1 salto | Empieza el salto diagonal corto. | `md/src/prota.c:202`, macro `Estado_Saltar_Lado_Corto` en la 205 | lo reproduce |
| `H Prota.asm:458` | 1 salto | Empieza el salto vertical largo. | `md/src/prota.c:202`, macro `Estado_Saltar_Vert` en la 206 | lo reproduce |
| `H Prota.asm:469` | 1 salto | Empieza el salto vertical corto. | `md/src/prota.c:202`, macro `Estado_Saltar_Vert_Corto` en la 207 | lo reproduce |
| `H Statics.asm:85` | 7 selección | Al pintar la pieza de arriba del puzle 2 (`Objeto_T2_Superior`): al construir la sala y cada vez que se gira la trama. | `md/src/objetos.c:114` (`puzzle2Superior`) | lo reproduce |
| `H Statics.asm:124` | 7 selección | Igual, en el puzle 3 (`Objeto_T3_Superior`). | `md/src/objetos.c:121` (`puzzle3Superior`) | lo reproduce |
| `H Statics.asm:132` | 6 coger | Al coger un objeto normal o aleatorio (`Objeto_Normal_Trigger` / `Objeto_Aleatorio_Trigger`). | `md/src/objetos.c:407` (`TRIG_NORMAL`; el aleatorio se exporta con ese trigger) | lo reproduce |
| `H Statics.asm:401` | 2 muerte | Fallo del puzle 2 (`muere_OCP2T`): muerte, una vida menos y tintas blancas. | `md/src/objetos.c:369` pone `CHECK_MUERTE` y el efecto sale en `md/src/main.c:561` | lo reproduce |
| `H Statics.asm:512` | 7 selección | Teletransporte de los objetos 34 y 35, antes de elegir la sala de destino. | `md/src/objetos.c:269` | lo reproduce |
| `H Statics.asm:623` | 6 coger | `Desactiva_Objeto_A_SND`. La llama el trigger de trama cuando la llave ya está cogida y se abre la puerta. | `md/src/objetos.c:254` | lo reproduce |
| `H Statics.asm:817` | 4 abrir | `Scroll_Puerta`, después del fundido, cuando `Sig_Interrupcion` llega a 5. La puerta 64 sale antes (`RET Z`). La 63 hace `CALL Z,anula_puerta_64` (desactiva la 64 con `Desactiva_Objeto_A`, que acaba en `RET`) y **sigue**: también llega a esta línea y suena. | `md/src/main.c:443`, desde `scrollPuerta` (`md/src/objetos.c:100`). La 64 tampoco suena. La 63 también: el port sigue y pide el efecto, igual que el original. El fondo del final (`finalFondo53`) abre la puerta de golpe y no lo pide (`puertaInstante`). | lo reproduce (corregido tras revisar: la puerta 63 suena también en el original) |
| `H Statics.asm:961` | 7 selección | Pieza buena del puzle de la sala 13, mientras no es la última (esa abre la puerta y no pasa por aquí). | `md/src/objetos.c:328` | lo reproduce |
| `H Statics.asm:997` `CALL Z` | 5 plataforma | Pieza mala del puzle de la sala 13 (`muere_por_puzzle`). Se llega con `JP NZ` desde la 927, así que Z está a 0 y `CALL Z` no entra. Activa los sprites 2, 3 y 5 sin efecto. | sin llamada. `md/src/objetos.c:319` solo activa esos enemigos | no lo reproduce, y el original tampoco llega a ejecutarlo |

## El port pide efecto sin un `Toca_FX` de partida

Estos no sustituyen a ninguna fila de arriba. El menú y la pausa son de la Mega Drive.

| Dónde | Efecto | Cuándo |
|---|---|---|
| `md/src/menus.c:364`, `:369`, `:451`, `:482`, `:495`, `:536`, `:540` | 7 selección | Moverse o aceptar en el título, las opciones y la elección de zona |
| `md/src/pausa.c:86`, `:105`, `:113`, `:120`, `:128`, `:141` | 7 selección | Moverse o aceptar en la pausa |
| `md/src/prueba_sonido.c:129` | el que se está editando | ROM de prueba del editor de efectos |
