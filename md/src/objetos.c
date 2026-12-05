// Objetos de las pantallas (statics). Ver objetos.h.
#include "objetos.h"
#include "statics_data.h"
#include "prota.h"                      // BIT_*

#define DUREZAS_TOTAL       136         // H Constantes.asm: tiles < 136 son pared, < 143 matan, el resto vacío
#define DUREZAS_MATAN       143
#define ANCHO_MAPA_PX       256
#define ALTO_MAPA_PX_OBJ    128

Objetos obj;
ObjPintaTile objPintaTile;

void objNuevaPartida(void)
{
    for (u8 i = 0; i < NUMERO_OBJETOS; i++) obj.estado[i] = 1;
    obj.puzzle13 = 0;
}

// Asigna_Durezas (H Pantallas-Tiles.asm). El par de bits sale con SRL E / RLA dos veces: las columnas 1 y 2 de cada
// grupo de 4 quedan cambiadas (Lee_Durezas lee igual, ver protaLeeDurezas).
void objAsignaDureza(u8 y, u8 x, u8 tile, u8 objeto)
{
    u8 col = x >> 3;
    u16 off = (u16)y + (col >> 2);
    u8 par = (u8)(((col & 1) << 1) | ((col >> 1) & 1));
    u8 b;
    if (tile < DUREZAS_TOTAL) b = BIT_TOTAL;
    else if (tile < DUREZAS_MATAN) b = BIT_MATAN;
    else b = 0;
    if (objeto) b = BIT_OBJETO;
    if (off >= 128) return;             // el original escribiría detrás de MAPA_DUREZAS (no pasa en estas pantallas)
    u8 sh = (u8)(6 - 2 * par);
    obj.durezas[off] = (u8)((obj.durezas[off] & ~(3 << sh)) | (b << sh));
}

// Pinta_Supertile1_HL / Pinta_Supertile1_HL_Rotado: tiles de izquierda a derecha (en espejo, de derecha a izquierda
// empezando en x + (ancho-1)*8). Una columna que se sale por la derecha pasa a X = 255: no se pinta, pero su dureza se
// asigna (en la columna 31). Se para al pasar de la línea 128.
void objPintaStile(u8 k, u8 x, u8 y, u8 espejo, u8 objeto)
{
    u8 cab = stile_cab[k];
    u8 ancho = (cab >> 4) & 7, alto = cab & 15;
    const u16 *md = &stile_md[stile_off[k]];
    const u8 *orig = &stile_orig[stile_off[k]];
    if (espejo) x = (u8)(x + (ancho - 1) * 8);
    for (u8 f = 0; f < alto; f++)
    {
        u8 c = x;
        for (u8 i = 0; i < ancho; i++)
        {
            if (obj.asigna_durezas) objAsignaDureza(y, c, *orig, objeto);
            if (c != 255 && objPintaTile) objPintaTile(c >> 3, y >> 3, (u16)(*md | (espejo ? 0x800 : 0)));
            if (espejo) c = (c == 0) ? 255 : (u8)(c - 8);
            else c = (c >= ANCHO_MAPA_PX - 8) ? 255 : (u8)(c + 8);
            md++; orig++;
        }
        y += 8;
        if (y >= ALTO_MAPA_PX_OBJ) break;
    }
}

// Ejecuta_Constructores_Statics, con los constructores de la zona 1
static void constructor(const Static *s)
{
    switch (s->cons)
    {
    case CONS_NORMAL:                   // Objeto_Normal_Cons: solo si sigue ahí
    case CONS_TRAMAPUZZLE:              // Objeto_TramaPuzzle_Cons: igual
        if (obj.estado[s->id]) objPintaStile(s->stile, s->x, s->y, 0, 1);
        break;
    case CONS_TRAMA:                    // Objeto_Trama_Cons / Objeto_TT_Cons: siempre
        objPintaStile(s->stile, s->x, s->y, 0, 1);
        break;
    case CONS_PUZZLE:                   // Objeto_Puzzle_Cons: el color actual del indicador (*dstilet_puzzle13)
        objPintaStile(stile_colores13[obj.puzzle13], s->x, s->y, 0, 1);
        break;
    case CONS_PUERTA:                   // Objeto_Puerta_Cons: dureza normal, en espejo si lleva el bit 15
        objPintaStile(s->stile, s->x, s->y, s->espejo, 0);
        // TODO paso 3: si está abierta (estado 0), Scroll_Puerta
        break;
    }
}

void objCargaSala(u8 n, const u8 *durezas)
{
    for (u8 i = 0; i < 128; i++) obj.durezas[i] = durezas[i];
    obj.asigna_durezas = 1;
    for (u8 i = 0; i < MAX_STATICS; i++) obj.st[i].id = 255;
    if (n >= 56) return;
    const StaticDef *d = &statics_def[statics_ini[n]];
    for (u8 i = 0; i < statics_num[n] && i < MAX_STATICS; i++)
    {
        obj.st[i] = d[i];               // comun_otro_statics
        constructor(&obj.st[i]);
    }
}
