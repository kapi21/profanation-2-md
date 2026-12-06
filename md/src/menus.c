#include <genesis.h>
#include "menus.h"
#include "vram.h"
#include "test.h"
#include "textos.h"
#include "splash_data.h"

/* ---------------------------------------------------------------- ritmo y paletas */

static u16 palDestino[64];                  /* las 4 paletas del menu a brillo 8 */
static u8 brillo;                           /* 0 (negro) - 8 */
static bool palSucia;
static u8 ciclo;
void (*menuFadeFx)(s8 k) = NULL;

static void palEscribe(void)                /* justo despues del vblank: CRAM sin puntos en consola */
{
    u16 t[64];
    for (u8 i = 0; i < 64; i++)
    {
        u16 c = palDestino[i];
        u16 r = ((c >> 1) & 7) * brillo / 8, g = ((c >> 5) & 7) * brillo / 8, b = ((c >> 9) & 7) * brillo / 8;
        t[i] = (b << 9) | (g << 5) | (r << 1);
    }
    PAL_setColors(0, t, 64, CPU);
    palSucia = FALSE;
}

bool menuFrame(void)
{
    SYS_doVBlankProcess();
    if (palSucia) palEscribe();
    if (IS_PAL_SYSTEM) return TRUE;
    if (++ciclo == 6) { ciclo = 0; return FALSE; }
    return TRUE;
}

void menuPaso(void) { while (!menuFrame()); }

void menuPalSet(u8 n, const u16 *colores)
{
    memcpy(&palDestino[(n & 3) * 16], colores, 32);
    palSucia = TRUE;
}

void menuNegro(void) { brillo = 0; palSucia = TRUE; }

void menuFadeOut(void)
{
    while (brillo > 0)
    {
        brillo--;
        palSucia = TRUE;
        menuPaso();
        if (menuFadeFx) menuFadeFx(brillo);
        menuPaso();
    }
    if (menuFadeFx) menuFadeFx(-1);
}

void menuFadeIn(void)
{
    if (menuFadeFx) menuFadeFx(brillo);
    while (brillo < 8)
    {
        brillo++;
        palSucia = TRUE;
        menuPaso();
        if (menuFadeFx) menuFadeFx(brillo);
        menuPaso();
    }
    if (menuFadeFx) menuFadeFx(-1);
}

/* ---------------------------------------------------------------- mando */

static u16 padAnt;

void menuEsperaSuelta(void)
{
    while (READ_PAD()) menuFrame();
    padAnt = 0;
}

u16 menuPulsado(void)
{
    u16 j = READ_PAD(), e = j & ~padAnt;
    padAnt = j;
    return e;
}

/* ---------------------------------------------------------------- pantalla y textos */

void menuLimpia(void)
{
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_resetSprites();
    VDP_updateSprites(1, CPU);
}

void textoPinta(VDPPlane plano, u8 col, u8 fila, const char *s, u16 pal)
{
    u16 row[32];
    u8 n = 0;
    for (; s[n] && col + n < 32; n++)
    {
        u16 t = textoTile(s[n]);
        if (t == TEXTO_NO_HAY) t = textoTile(' ');
        row[n] = TILE_ATTR_FULL(pal, TRUE, FALSE, FALSE, FUENTE_TILE + t);
    }
    if (n) VDP_setTileMapDataRow(plano, row, fila, col, n, CPU);
}

u8 textoCentro(const char *s)
{
    u8 n = strlen(s);
    return n >= 32 ? 0 : (32 - n) / 2;
}

/* ---------------------------------------------------------------- presentacion */

/* Como en OPA (intro.c): dos pantallas con fundido (8 pasos de 3), ~3 s cada una. El logo (splash_data, PAL0) en el
   plano B y el texto con la tipografia del juego (PAL2, tintas del marcador) en el plano A. */
void splashShow(void)
{
    bool todas = FALSE;
    menuEsperaSuelta();
    VDP_loadTileData(fuente_tiles, FUENTE_TILE, FUENTE_TILE_COUNT, CPU);
    menuPalSet(PAL2, marcador_palette);
    for (u8 n = 0; n < NUM_SPLASH && !todas; n++)
    {
        const SplashDef *s = &splashes[n];
        menuNegro();
        menuFrame();
        menuLimpia();
        VDP_loadTileData(s->tiles, MENU_TILE, s->ntiles, CPU);
        VDP_setTileMapDataRectEx(BG_B, s->map, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, MENU_TILE), 0, 0, 32, 28, 32, CPU);
        const char *t = texto(n == 0 ? TX_PRESENTA : TX_UN_JUEGO_DE);
        textoPinta(BG_A, textoCentro(t), s->filaTexto, t, PAL2);
        menuPalSet(PAL0, s->pal);
        bool salta = FALSE;
        for (u8 k = 1; k <= 8 && !salta; k++)
            for (u8 f = 0; f < 3; f++)
            {
                if (f == 0) { brillo = k; palSucia = TRUE; }
                menuPaso();
                u16 e = menuPulsado();
                if (e & BUTTON_START) todas = TRUE;
                if (e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) salta = TRUE;
            }
        for (u8 f = 0; f < 150 && !salta; f++)      /* 3 s */
        {
            menuPaso();
            u16 e = menuPulsado();
            if (e & BUTTON_START) todas = TRUE;
            if (e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) salta = TRUE;
        }
        menuFadeOut();
    }
    menuLimpia();
    menuEsperaSuelta();
}
