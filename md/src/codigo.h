// Codigo de acceso (easter egg del editor de efectos). Sin SGDK: se compila igual en la ROM y en PC
// (md/tests/test_codigo.c). Secuencia: arriba, arriba, abajo, abajo, izq, der, izq, der, B, A (Konami).
#pragma once
#include "opciones.h"

enum { CODIGO_NADA, CODIGO_AVANCE, CODIGO_OK, CODIGO_FALLO };

typedef struct { u8 pos; } Codigo;

#define CODIGO_LEN  10

void codigoIni(Codigo *c);
// boton: flanco BUTTON_* (uno). Avanza, abre, o reinicia (si el fallo coincide con el primero, pos = 1).
u8 codigoPaso(Codigo *c, u16 boton);
