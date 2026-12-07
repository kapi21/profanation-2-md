// MODO MD en el menu. Ver menufx.h. Adaptado de OPA_SMS/ports/md/src/titlefx.c (mismo autor del port).
#include <genesis.h>
#include "menufx.h"
#include "vram.h"
#include "menu_data.h"
#include "opciones.h"
#include "menus.h"
#include "malos.h"

/* ---------------------------------------------------------------- ondulacion */

/* Scroll horizontal por lineas con una onda; cuanto mas oscuro el fundido, mas amplitud. Por la cola de DMA (en el
   vblank): el buffer es estatico. */
static s16 waveBuf[224];
static u16 wavePh;
static bool waveOn;

void waveFx(s8 k)
{
    if (k < 0)
    {
        if (!waveOn) return;
        VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
        VDP_setHorizontalScroll(BG_A, 0);
        VDP_setHorizontalScroll(BG_B, 0);
        waveOn = FALSE;
        return;
    }
    s16 amp = (8 - k) * 3;
    wavePh += 56;
    for (u16 y = 0; y < 224; y++) waveBuf[y] = (amp * sinFix16((y * 14 + wavePh) & 1023)) >> FIX16_FRAC_BITS;
    if (!waveOn) { VDP_setScrollingMode(HSCROLL_LINE, VSCROLL_PLANE); waveOn = TRUE; }
    VDP_setHorizontalScrollLine(BG_A, 0, waveBuf, 224, DMA_QUEUE);
    VDP_setHorizontalScrollLine(BG_B, 0, waveBuf, 224, DMA_QUEUE);
}

/* ---------------------------------------------------------------- brillo del logo */

/* Con el modo sombra/brillo del VDP, un pixel de sprite con PAL3 color 14 no se dibuja: aclara lo que hay debajo. Una
   franja inclinada de esos pixeles cruza el logo, recortada a su silueta (pixeles no negros de los tiles del titulo en
   las filas del logo), asi el negro de alrededor no se aclara. En ese modo los tiles sin prioridad salen a media luz:
   el plano B del titulo va con prioridad mientras dura (los textos ya la llevan). */
#define SH_FILA0    (ROOM_Y + 2)            /* filas del logo en la pantalla (Vuelca_Marcador: lineas 13-76) */
#define SH_FILAS    8
#define SH_COLS     6                       /* columnas de tiles que puede tocar la franja a la vez */
#define SH_BAND     10                      /* ancho de la franja en px */
#define SH_STEP     3                       /* px por paso */
#define SH_PAUSA    200                     /* pasos entre pasadas (4 s) */
#define SH_TILE     (MALO_TILE - SH_COLS * SH_FILAS)   /* tiles de la franja, entre los del menu y los enemigos */

static u32 mascara[SH_FILAS * 8][32];       /* por linea y tile: nibble 0xE donde hay logo */
static u8 lx0, lw;                          /* columnas del logo */
static bool hecha, activo, visible;
static s16 pos;
static u16 espera;
static u32 shTiles[SH_COLS * SH_FILAS * 8];

static void mascaraHaz(void)
{
    u8 c0 = 32, c1 = 0;
    for (u8 r = 0; r < SH_FILAS; r++)
        for (u8 c = 0; c < 32; c++)
        {
            u16 v = menu_map[(SH_FILA0 - ROOM_Y + r) * 32 + c];
            const u32 *t = &menu_tiles[v * 8];
            for (u8 y = 0; y < 8; y++)
            {
                u32 m = 0;
                for (u8 x = 0; x < 8; x++)
                    if ((t[y] >> (28 - x * 4)) & 15) m |= 0xEUL << (28 - x * 4);
                mascara[r * 8 + y][c] = m;
                if (m) { if (c < c0) c0 = c; if (c > c1) c1 = c; }
            }
        }
    lx0 = c0;
    lw = c0 > c1 ? 0 : c1 - c0 + 1;
    hecha = TRUE;
}

/* franja con su borde izquierdo en pos (px desde el borde izquierdo del logo) en la linea de abajo; inclinada: sube 1 px
   a la derecha cada 2 lineas */
static void franjaTiles(void)
{
    const u16 hpx = SH_FILAS * 8;
    s16 tc0 = pos >> 3;
    for (u8 s = 0; s < SH_COLS; s++)
    {
        s16 tc = tc0 + s;
        for (u8 r = 0; r < SH_FILAS; r++)
            for (u8 y = 0; y < 8; y++)
            {
                u32 m = 0;
                if (tc >= 0 && tc < lw)
                {
                    u16 ly = r * 8 + y;
                    s16 lo = pos + ((hpx - 1 - ly) >> 1) - tc * 8, hi = lo + SH_BAND;
                    if (lo < 0) lo = 0;
                    if (hi > 8) hi = 8;
                    if (lo < hi)
                    {
                        u32 band = 0xFFFFFFFFUL >> (lo * 4);
                        if (hi < 8) band &= ~(0xFFFFFFFFUL >> (hi * 4));
                        m = mascara[ly][lx0 + tc] & band;
                    }
                }
                shTiles[(s * SH_FILAS + r) * 8 + y] = m;
            }
    }
    VDP_loadTileData(shTiles, SH_TILE, SH_COLS * SH_FILAS, DMA_QUEUE);
}

void shineStart(void)
{
    if (!opt.modoMD || activo) return;
    if (!hecha) mascaraHaz();
    if (!lw) return;
    VDP_setTileMapDataRectEx(BG_B, menu_map, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, MENU_TILE), 0, ROOM_Y, 32, 16, 32, CPU);
    VDP_setHilightShadow(TRUE);
    activo = TRUE;
    visible = FALSE;
    espera = 60;
}

void shineStop(void)
{
    if (!activo) return;
    if (visible)                            /* fuera la franja antes de apagar el modo: sin el, PAL3[14] se ve negro */
    {
        VDP_setSpriteLink(NUMERO_MALOS, 0);
        VDP_updateSprites(1 + NUMERO_MALOS, DMA_QUEUE);
        menuFrame();
    }
    VDP_setHilightShadow(FALSE);
    activo = visible = FALSE;
}

void menuFxReset(void) { activo = visible = waveOn = FALSE; }

void shineTick(void)
{
    if (!activo) return;
    if (espera)
    {
        if (--espera == 0) pos = -(s16)(SH_FILAS * 4 + SH_BAND);
        return;
    }
    pos += SH_STEP;
    if (pos >= lw * 8) { visible = FALSE; espera = SH_PAUSA; return; }
    franjaTiles();
    visible = TRUE;
}

u8 shineSprites(u8 primero)
{
    if (!activo || !visible) return 0;
    s16 tc0 = pos >> 3;
    u8 n = 0;
    for (u8 s = 0; s < SH_COLS; s++)
        for (u8 parte = 0; parte < 2; parte++)          /* por columna, dos sprites de 1x4 tiles */
        {
            u8 i = primero + n;
            s16 sx = lx0 * 8 + (tc0 + s) * 8;
            if (sx < -7) sx = -7;                       /* x = 0 en la tabla cortaria los sprites de debajo */
            VDP_setSpriteFull(i, sx, (SH_FILA0 + parte * 4) * 8, SPRITE_SIZE(1, 4),
                              TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, SH_TILE + s * SH_FILAS + parte * 4), i + 1);
            n++;
        }
    VDP_setSpriteLink(primero + n - 1, 0);
    return n;
}
