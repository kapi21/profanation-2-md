#include "opciones.h"
#include "prota.h"

Opciones opt;

void opDefecto(Opciones *o)
{
    o->idioma = IDIOMA_ES;
    o->volMusica = 7;
    o->volFx = 7;
    o->botones = 0;
    o->cruceta = 1;
    o->colores = 0;
    o->modoMD = 0;
    o->zonas = 0;
}

static const u8 MARCA[4] = {'P', 'R', 'F', '2'};

static void aBytes(const Opciones *o, u8 d[8])
{
    d[0] = o->idioma; d[1] = o->volMusica; d[2] = o->volFx; d[3] = o->botones;
    d[4] = o->cruceta; d[5] = o->colores; d[6] = o->modoMD; d[7] = o->zonas;
}

void opEscribe(const Opciones *o, u8 buf[OP_SRAM_BYTES])
{
    u8 suma = 0;
    for (u8 i = 0; i < 4; i++) buf[i] = MARCA[i];
    aBytes(o, &buf[4]);
    for (u8 i = 0; i < 12; i++) suma += buf[i];
    buf[12] = (u8)~suma;
    buf[13] = buf[14] = buf[15] = 0;
}

static const u8 MARCA_INTRO[INTRO_SRAM_BYTES] = {'I', 'N', 'T', 'R'};

bool introVista(const u8 buf[INTRO_SRAM_BYTES])
{
    for (u8 i = 0; i < INTRO_SRAM_BYTES; i++)
        if (buf[i] != MARCA_INTRO[i]) return FALSE;
    return TRUE;
}

void introMarca(u8 buf[INTRO_SRAM_BYTES])
{
    for (u8 i = 0; i < INTRO_SRAM_BYTES; i++) buf[i] = MARCA_INTRO[i];
}

static const u8 MARCA_FINAL[FINAL_SRAM_BYTES] = {'F', 'I', 'N', 'L'};

bool finalVista(const u8 buf[FINAL_SRAM_BYTES])
{
    for (u8 i = 0; i < FINAL_SRAM_BYTES; i++)
        if (buf[i] != MARCA_FINAL[i]) return FALSE;
    return TRUE;
}

void finalMarca(u8 buf[FINAL_SRAM_BYTES])
{
    for (u8 i = 0; i < FINAL_SRAM_BYTES; i++) buf[i] = MARCA_FINAL[i];
}

bool opLee(Opciones *o, const u8 buf[OP_SRAM_BYTES])
{
    u8 suma = 0;
    opDefecto(o);
    for (u8 i = 0; i < 4; i++)
        if (buf[i] != MARCA[i]) return FALSE;
    for (u8 i = 0; i < 12; i++) suma += buf[i];
    if (buf[12] != (u8)~suma) return FALSE;
    const u8 *d = &buf[4];
    if (d[0] >= IDIOMA_NUM || d[1] > 7 || d[2] > 7 || d[3] > 1 || d[4] > 1 || d[5] > 1 || d[6] > 1 || d[7] > 7)
        return FALSE;
    o->idioma = d[0]; o->volMusica = d[1]; o->volFx = d[2]; o->botones = d[3];
    o->cruceta = d[4]; o->colores = d[5]; o->modoMD = d[6]; o->zonas = d[7];
    return TRUE;
}

void opMigraPrf1(Opciones *o, u8 modoMD)
{
    o->colores = modoMD ? 1 : 0;
    o->cruceta = modoMD ? 0 : 1;
}

u8 opTeclado(const Opciones *o, u16 pad)
{
    u8 t = 0;
    u16 largo = o->botones ? BUTTON_A : BUTTON_B;
    u16 corto = o->botones ? BUTTON_B : BUTTON_A;
    if (o->cruceta) { largo |= BUTTON_UP; corto |= BUTTON_DOWN; }
    if (pad & largo) t |= 1 << JOY_UP;
    if (pad & corto) t |= 1 << JOY_DOWN;
    if (pad & BUTTON_LEFT) t |= 1 << JOY_LEFT;
    if (pad & BUTTON_RIGHT) t |= 1 << JOY_RIGHT;
    return t;
}

u8 tlVolumen(u8 tl, u8 vol)
{
    if (tl >= 127 || vol == 0) return 127;
    u16 t = tl + (u16)(7 - vol) * 4;
    return t > 127 ? 127 : (u8)t;
}

u8 zonasOfrecidas(u8 zonas, u8 lista[4])
{
    u8 n = 0;
    if (!(zonas & 7)) return 0;
    lista[n++] = ZONA_TEMPLO;
    lista[n++] = ZONA_SELVA;
    if (zonas & 2) lista[n++] = ZONA_HIELO;
    if (zonas & 4) lista[n++] = ZONA_FUEGO;
    return n;
}
