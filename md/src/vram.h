// Reparto de la VRAM (tiles) y de la pantalla H32 (256x224) del port.
//
// Partida: juego en el plano B filas ROOM_Y..ROOM_Y+15 (32x16 tiles), marcador en el plano A desde MARC_Y (32x8) y
// una fila de textos debajo. Tiles: pantallas, Abu, marcador, enemigos, bloque de la puerta y la tipografía, en ese
// orden desde TILE_USER_INDEX (unos 1290 de los 1440 que quedan antes de la fuente de SGDK, que no se usa).
//
// Menú (presentación, título, opciones): la tipografía se queda en FUENTE_TILE y los tiles del menú van desde
// MENU_TILE, encima de los de la partida; la partida los recarga todos al empezar (partidaJuega en main.c).
#pragma once
#include <genesis.h>
#include "room_data.h"
#include "abu_data.h"
#include "marcador_data.h"
#include "malos_data.h"
#include "fuente_data.h"

#define ROOM_Y      2                       /* fila de tiles donde empieza la zona de juego */
#define ABU_TILE    (TILE_USER_INDEX + ROOM_TILE_COUNT)
#define MARC_TILE   (ABU_TILE + ABU_FRAMES * 2 * 4)
#define MALO_TILE   (MARC_TILE + MARCADOR_TILE_COUNT)   /* fotogramas de los enemigos (malos_data) */
#define PUERTA_TILE (MALO_TILE + MALOS_TILE_COUNT)   /* Scroll_Puerta: el bloque de la puerta */
#define PUERTA_MAX  64                      /* tiles del bloque (la puerta del puzle 13: 4x14) */
#define FUENTE_TILE (PUERTA_TILE + PUERTA_MAX)  /* tipografia del juego (fuente_data, textos.c) */
#define MARC_Y      (ROOM_Y + ROOM_H)       /* fila de tiles donde empieza el marcador */
#define TEXTO_Y     (MARC_Y + MARCADOR_H)   /* fila de textos debajo del marcador (modo, DEV, PANT nn) */

#define MENU_TILE   TILE_USER_INDEX         /* tiles del menu: hasta FUENTE_TILE */
#define MENU_TILE_MAX (FUENTE_TILE - MENU_TILE)
