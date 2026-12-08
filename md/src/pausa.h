// Pausa de la partida (extra de la MD): mapa de la zona (mapa.c) y opciones. Bloquea hasta que se cierra.
#pragma once
#include <genesis.h>

enum { PAUSA_SIGUE, PAUSA_SALIR };

// sala = numero de pantalla del original; todas = el mapa entero (modo desarrollo)
u8 pausaMenu(u8 sala, u8 variante, bool todas);
