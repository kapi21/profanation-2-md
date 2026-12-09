#include "codigo.h"

/* Konami: UP UP DOWN DOWN LEFT RIGHT LEFT RIGHT B A. En el titulo ARRIBA/ABAJO mueven el cursor;
   B y A no confirman la opcion mientras el codigo avanza (tituloMenu mira CODIGO_AVANCE/OK). */
static const u16 SECUENCIA[CODIGO_LEN] = {
    BUTTON_UP, BUTTON_UP, BUTTON_DOWN, BUTTON_DOWN,
    BUTTON_LEFT, BUTTON_RIGHT, BUTTON_LEFT, BUTTON_RIGHT,
    BUTTON_B, BUTTON_A
};

void codigoIni(Codigo *c) { c->pos = 0; }

u8 codigoPaso(Codigo *c, u16 boton)
{
    if (!boton) return CODIGO_NADA;
    /* un solo boton de interes; si vienen varios, el primero que coincida con lo esperado */
    u16 esperado = SECUENCIA[c->pos];
    if (boton & esperado)
    {
        c->pos++;
        if (c->pos >= CODIGO_LEN) { c->pos = 0; return CODIGO_OK; }
        return CODIGO_AVANCE;
    }
    /* fallo: si es el primero de la secuencia, cuenta como inicio */
    if (boton & SECUENCIA[0]) { c->pos = 1; return CODIGO_AVANCE; }
    c->pos = 0;
    return CODIGO_FALLO;
}
