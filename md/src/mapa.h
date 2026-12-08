// Mapa de la pausa (extra de la MD): salas visitadas, posicion de las salas de cada zona segun sus salidas y miniaturas
// en tiles. Sin SGDK: se compila igual en la ROM y en PC (md/tests/test_mapa.c).
#pragma once
#include "room_data.h"
#include "opciones.h"
#ifdef HOST_TEST
typedef int8_t s8;
#endif

#define MAPA_NO_ZONA    255
#define MAPA_SALAS_ZONA 13
#define MAPA_CEL_W      34      // sala de 32x16 px (1 px por tile) con 1 px de margen para el marco
#define MAPA_CEL_H      18
#define MAPA_TILES_MAX  306     // fuego: 17x18 tiles

enum { MAPA_C_FONDO, MAPA_C_HUECO, MAPA_C_SOLIDO, MAPA_C_MATA, MAPA_C_MARCO };

typedef struct { u8 n, col, fila; } MapaSala;

void mapaNueva(void);                       // ninguna sala visitada
void mapaVisita(u8 n);                      // numero de pantalla del original
bool mapaVisitada(u8 n);
u8 mapaZona(u8 n);                          // ZONA_* o MAPA_NO_ZONA

// Salas de la zona alcanzables por room_nav desde la de salida, con col/fila desde 0. Devuelve cuantas.
u8 mapaDisposicion(u8 zona, MapaSala salas[MAPA_SALAS_ZONA], u8 *cols, u8 *filas);

// Mapa en tiles 4bpp (colores MAPA_C_*), por filas de tiles. todas = tambien las no visitadas; marco en la sala actual.
// variante = la del puzle de colores (elige la copia de room_data). tiles: MAPA_TILES_MAX * 8 palabras.
void mapaCompone(u8 zona, u8 actual, u8 variante, bool todas, u32 *tiles, u8 *anchoT, u8 *altoT);
