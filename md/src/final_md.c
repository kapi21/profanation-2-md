// Pintado del final y del OUTTRO (final.c). Salas 53/55, textos End/Outtro, sprites Phantis/Camelot.
#include <genesis.h>
#include <string.h>
#include "menus.h"
#include "final.h"
#include "final_data.h"
#include "textos.h"
#include "vram.h"
#include "menufx.h"
#include "room_data.h"
#include "abu_data.h"
#include "marcador_data.h"

#define TEL_ANCHO       31
#define FIG_TILE        (TILE_USER_INDEX + ROOM_TILE_COUNT)   /* Phantis/Camelot encima de las salas */
#define FIG_X0          (0x1C * 4)          /* SPRITE1._X = #1C (bytes CPC -> px MD) */
#define FIG_Y0          (ROOM_Y * 8 + 0x58)
#define FONT_OP_TILE    (FIG_TILE + FINAL_TILE_COUNT)   /* tipografía con fondo opaco (negro), detrás de las figuras */

_Static_assert(FONT_OP_TILE + FUENTE_TILE_COUNT <= PUERTA_TILE, "tiles del final pisan el bloque de la puerta");

/* Los textos del original llevan el fondo en negro (cada letra es un tile con tinta 0). En la MD la tinta 0 es
   transparente: copia de la tipografía con ese pixel en el color 15, que en PAL2 es negro. */
static void fuenteOpaca(void)
{
    static u32 t[FUENTE_TILE_COUNT * 8];
    for (u16 i = 0; i < FUENTE_TILE_COUNT * 8; i++)
    {
        u32 w = fuente_tiles[i], r = 0;
        for (u8 k = 0; k < 8; k++)
        {
            u32 n = (w >> (28 - 4 * k)) & 15;
            r = (r << 4) | (n ? n : 15);
        }
        t[i] = r;
    }
    VDP_loadTileData(t, FONT_OP_TILE, FUENTE_TILE_COUNT, CPU);
    textoTileBase = FONT_OP_TILE;
}

static void salaPintaN(u8 n)
{
    u16 row[ROOM_W];
    if (n == 53) { finalFondo53(); return; }
    u8 r = 0;
    while (r < ROOM_COUNT && room_numbers[r] != n) r++;
    if (r == ROOM_COUNT) return;
    for (u8 y = 0; y < ROOM_H; y++)
    {
        for (u8 x = 0; x < ROOM_W; x++)
        {
            u16 v = room_maps[r][y * ROOM_W + x];
            row[x] = TILE_ATTR_FULL(PAL0, FALSE, FALSE, (v & 0x800) != 0, TILE_USER_INDEX + (v & 0x7FF));
        }
        VDP_setTileMapDataRow(BG_B, row, ROOM_Y + y, 0, ROOM_W, CPU);
    }
}

static void figuraPinta(u8 cual)
{
    if (!cual)
    {
        for (u8 i = 0; i < 4; i++)
            VDP_setSpriteFull(i, -32, -32, SPRITE_SIZE(2, 2), 0, i + 1 < 4 ? i + 1 : 0);
        VDP_updateSprites(4, DMA);
        return;
    }
    u16 base = FIG_TILE + (cual == 1 ? FINAL_PHANTIS_TILE : FINAL_CAMELOT_TILE);
    for (u8 i = 0; i < 4; i++)
    {
        s16 x = FIG_X0 + (i & 1) * 16;
        s16 y = FIG_Y0 + (i >> 1) * 16;
        VDP_setSpriteFull(i, x, y, SPRITE_SIZE(2, 2),
                          TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, base + i * 4), i + 1 < 4 ? i + 1 : 0);
    }
    VDP_updateSprites(4, DMA);
}

static void textoPaso(u8 paso, const char *scrollBuf)
{
    u8 id = finalTextoId(paso);
    if (id == 255) return;
    u8 col = finalTextoX(paso);
    u8 fila = ROOM_Y + finalTextoY(paso);
    if (finalScroll(paso))
        textoPinta(BG_A, 0, fila, scrollBuf, PAL2);
    else
        textoPinta(BG_A, col, fila, texto(id), PAL2);
}

static void pantallaFinal(u8 paso, u8 salaAnt)
{
    u8 sala = finalSala(paso);
    if (sala == 0) sala = 53;               /* templo hasta la 55 */
    if (sala != salaAnt || paso == FINAL_TERR1 || paso == FINAL_SALA55)
    {
        menuLimpia();
        salaPintaN(sala);
    }
    else
        VDP_clearTileMapRect(BG_A, 0, ROOM_Y, ROOM_W, ROOM_H);
    figuraPinta(finalSprite(paso));
}

void finalShow(bool repetida)
{
    Final f;
    char tel[TEL_ANCHO + 1];
    u16 p[16];
    u8 salaAnt = 0;

    menuFadeFx = NULL;
    menuNegro();
    menuFrame();
    menuLimpia();
    VDP_loadTileData(room_tiles, TILE_USER_INDEX, ROOM_TILE_COUNT, CPU);
    VDP_loadTileData(final_tiles, FIG_TILE, FINAL_TILE_COUNT, CPU);
    VDP_loadTileData(fuente_tiles, FUENTE_TILE, FUENTE_TILE_COUNT, CPU);
    palEstilo(p, pal_fondo[PAL_JUEGO]); menuPalSet(PAL0, p);
    palEstilo(p, pal_sprites[PAL_JUEGO]); menuPalSet(PAL1, p);
    palEstilo(p, marcador_palette); p[15] = 0; menuPalSet(PAL2, p);   /* 15 = fondo negro del texto */
    fuenteOpaca();
    menuFadeFx = opt.modoMD ? waveFx : NULL;
    menuMusica();

    finalIni(&f, repetida);
    pantallaFinal(f.paso, 255);
    salaAnt = 53;
    menuFadeIn();
    menuEsperaSuelta();
    memset(tel, ' ', TEL_ANCHO);
    tel[TEL_ANCHO] = 0;

    while (f.paso < FINAL_FIN)
    {
        if (menuFrame())
        {
            u16 e = menuPulsado();
            u8 id = finalTextoId(f.paso);
            const char *t = (id != 255 && finalScroll(f.paso)) ? texto(id) : "";
            bool tecla = (e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) != 0;
            u8 ev = finalPaso(&f, strlen(t), (e & BUTTON_A) != 0, (e & BUTTON_START) != 0, tecla);
            if (ev & FINAL_EV_SALIR) break;
            if (ev & FINAL_EV_LETRA)
            {
                if (f.letra == 0) { memset(tel, ' ', TEL_ANCHO); tel[TEL_ANCHO] = 0; }
                textoDesplaza(tel, TEL_ANCHO, t, f.letra);
                textoPinta(BG_A, 0, ROOM_Y + finalTextoY(f.paso), tel, PAL2);
            }
            if (ev & FINAL_EV_PASO)
            {
                if (f.paso >= FINAL_FIN) break;
                if (finalFunde(f.paso))
                {
                    menuFadeOut();
                    pantallaFinal(f.paso, salaAnt);
                    salaAnt = finalSala(f.paso) ? finalSala(f.paso) : 53;
                    if (!finalScroll(f.paso)) textoPaso(f.paso, tel);    /* End8: GAME OVER */
                    menuFadeIn();
                }
                else
                {
                    u8 s = finalSala(f.paso) ? finalSala(f.paso) : 53;
                    if (s != salaAnt) { pantallaFinal(f.paso, salaAnt); salaAnt = s; }
                    else
                    {
                        VDP_clearTileMapRect(BG_A, 0, ROOM_Y, ROOM_W, ROOM_H);
                        figuraPinta(finalSprite(f.paso));
                        if (!finalScroll(f.paso)) textoPaso(f.paso, tel);
                    }
                }
                memset(tel, ' ', TEL_ANCHO);
                tel[TEL_ANCHO] = 0;
                menuEsperaSuelta();
            }
        }
        VDP_setHorizontalScroll(BG_B, finalTiembla(&f) ? -8 : 0);
        if (finalSprite(f.paso)) figuraPinta(finalSprite(f.paso));
    }
    menuFadeOut();
    menuLimpia();
    VDP_setHorizontalScroll(BG_B, 0);
    textoTileBase = FUENTE_TILE;
    menuFadeFx = NULL;
}

void outtroShow(void)
{
    Outtro o;
    char tel[TEL_ANCHO + 1];
    u16 p[16];

    menuFadeFx = NULL;
    menuFadeOut();
    menuNegro();
    menuFrame();
    menuLimpia();
    VDP_loadTileData(fuente_tiles, FUENTE_TILE, FUENTE_TILE_COUNT, CPU);
    for (u8 i = 0; i < 16; i++) p[i] = 0;
    menuPalSet(PAL0, p);
    menuPalSet(PAL1, p);
    palEstilo(p, marcador_palette); menuPalSet(PAL2, p);   /* texto; marcador en negro = no se carga */
    menuFadeFx = opt.modoMD ? waveFx : NULL;
    menuMusica();
    menuFadeIn();
    menuEsperaSuelta();

    outtroIni(&o);
    memset(tel, ' ', TEL_ANCHO);
    tel[TEL_ANCHO] = 0;
    while (o.paso < OUTTRO_FIN)
    {
        if (menuFrame())
        {
            const char *t = texto(TX_OUTTRO);
            u8 ev = outtroPaso(&o, strlen(t));
            if (ev & OUTTRO_EV_LETRA)
            {
                if (o.letra == 0) { memset(tel, ' ', TEL_ANCHO); tel[TEL_ANCHO] = 0; }
                textoDesplaza(tel, TEL_ANCHO, t, o.letra);
                /* BC #5800 -> fila ROOM_Y + 11 */
                textoPinta(BG_A, 0, ROOM_Y + 11, tel, PAL2);
            }
            if (ev & OUTTRO_EV_PASO)
            {
                if (o.paso == OUTTRO_GAMEOVER)
                {
                    menuFadeOut();
                    menuLimpia();
                    textoPinta(BG_A, 12, ROOM_Y + 11, texto(TX_OUTTRO2), PAL2);  /* #5860 */
                    menuFadeIn();
                }
                else if (o.paso >= OUTTRO_FIN) break;
            }
        }
    }
    menuFadeOut();
    menuLimpia();
    menuFadeFx = NULL;
}
