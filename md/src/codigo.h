// Codigos de acceso del titulo. Sin SGDK: se compilan igual en la ROM y en PC (md/tests/test_codigo.c).
//  - Easter egg del editor de efectos: arriba, arriba, abajo, abajo, izq, der, izq, der, B, A (Konami).
//  - Modo desarrollo (solo para Jaime, no se anuncia): 12 pulsaciones, ver SECUENCIA_DEV en codigo.c.
#pragma once
#include "opciones.h"

enum { CODIGO_NADA, CODIGO_AVANCE, CODIGO_OK, CODIGO_FALLO };

typedef struct { u8 pos; } Codigo;

#define CODIGO_LEN      10
#define CODIGO_DEV_LEN  12

void codigoIni(Codigo *c);
// boton: flanco BUTTON_* (uno). Avanza, abre, o reinicia (si el fallo coincide con el primero, pos = 1).
u8 codigoPaso(Codigo *c, u16 boton);        // Konami (editor de efectos)
u8 codigoDevPaso(Codigo *c, u16 boton);     // modo desarrollo
