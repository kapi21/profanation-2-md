#include "codigo.h"

/* Konami: UP UP DOWN DOWN LEFT RIGHT LEFT RIGHT B A. En el titulo ARRIBA/ABAJO mueven el cursor;
   B y A no confirman la opcion mientras el codigo avanza (tituloMenu mira CODIGO_AVANCE/OK). */
static const u16 SECUENCIA[CODIGO_LEN] = {
    BUTTON_UP, BUTTON_UP, BUTTON_DOWN, BUTTON_DOWN,
    BUTTON_LEFT, BUTTON_RIGHT, BUTTON_LEFT, BUTTON_RIGHT,
    BUTTON_B, BUTTON_A
};

/* Modo desarrollo: 12 pulsaciones en el titulo, la primera una direccion (C, B, A y START confirman el menu y no pueden
   empezar el codigo) y la ultima START. Se desbloquea o se vuelve a bloquear cada vez que se completa. */
static const u16 SECUENCIA_DEV[CODIGO_DEV_LEN] = {
    BUTTON_DOWN, BUTTON_LEFT, BUTTON_DOWN, BUTTON_RIGHT, BUTTON_UP, BUTTON_UP,
    BUTTON_C, BUTTON_B, BUTTON_A, BUTTON_B, BUTTON_C, BUTTON_START
};

void codigoIni(Codigo *c) { c->pos = 0; }

static u8 paso(Codigo *c, u16 boton, const u16 *sec, u8 len)
{
    if (!boton) return CODIGO_NADA;
    /* un solo boton de interes; si vienen varios, el primero que coincida con lo esperado */
    u16 esperado = sec[c->pos];
    if (boton & esperado)
    {
        c->pos++;
        if (c->pos >= len) { c->pos = 0; return CODIGO_OK; }
        return CODIGO_AVANCE;
    }
    /* fallo: si es el primero de la secuencia, cuenta como inicio */
    if (boton & sec[0]) { c->pos = 1; return CODIGO_AVANCE; }
    c->pos = 0;
    return CODIGO_FALLO;
}

u8 codigoPaso(Codigo *c, u16 boton) { return paso(c, boton, SECUENCIA, CODIGO_LEN); }

u8 codigoDevPaso(Codigo *c, u16 boton) { return paso(c, boton, SECUENCIA_DEV, CODIGO_DEV_LEN); }
