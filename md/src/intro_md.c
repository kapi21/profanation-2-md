// La intro en pantalla: pinta lo que dice el guion (intro.c) con las piezas del menu. Salas 27-29 de room_data, textos
// del original y Abu cayendo. Ver docs/superpowers/specs/2026-12-08-menu-fase3-design.md.
#include <genesis.h>
#include "menus.h"
#include "intro.h"
#include "textos.h"
#include "test.h"
#include "vram.h"
#include "prota.h"
#include "menufx.h"

#define FECHA_FILA      (ROOM_Y + 10)       /* BC = #5070 y #5038 del original */
#define FECHA_COL       14
#define TEMPLO_COL      7
#define TEL_FILA        (ROOM_Y + 1)        /* BC = #0800 */
#define TEL_ANCHO       31
#define CRED_FILA       (ROOM_Y + 6)        /* #30, #38, #40 */
#define CRED_COL        15                  /* X = 120, con Abu a la izquierda; si no, 0 en el original */
#define CRED_COL_IZQ    3                   /* y aqui 3 (extra de la MD, visto bueno de Jaime): en la columna 0 pegaba al borde y casi
                                               salia de pantalla. Con Abu a la derecha (X = 192, columna 24) el texto mas largo
                                               (15 letras) acaba en la 17 */

static void salaPintaIntro(u8 n)
{
    u16 row[ROOM_W];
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

/* Lo que ya esta al entrar en un paso (en negro): la fecha, el templo o la sala */
static void pantalla(u8 paso)
{
    menuLimpia();
    if (paso == INTRO_FECHA) textoPinta(BG_A, FECHA_COL, FECHA_FILA, texto(TX_INTRO_FECHA), PAL2);
    else if (paso == INTRO_TEMPLO) textoPinta(BG_A, TEMPLO_COL, FECHA_FILA, texto(TX_INTRO_TEMPLO), PAL2);
    else salaPintaIntro(introSala(paso));
}

static void abuPinta(const Intro *in)
{
    u8 x, y;
    if (introAbu(in, &x, &y))
        VDP_setSpriteFull(0, x * 4, ROOM_Y * 8 + y, SPRITE_SIZE(2, 2),
                          TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, ABU_TILE + abu_anim[DSPR_CAYENDO][0] * 4), 0);
    else
        VDP_setSpriteFull(0, -32, -32, SPRITE_SIZE(2, 2), 0, 0);
    VDP_updateSprites(1, DMA);
}

void introShow(bool repetida)
{
    Intro in;
    char tel[TEL_ANCHO + 1];
    u16 p[16];

    menuFadeFx = NULL;
    menuNegro();
    menuFrame();
    menuLimpia();
    VDP_loadTileData(room_tiles, TILE_USER_INDEX, ROOM_TILE_COUNT, CPU);
    VDP_loadTileData(abu_tiles, ABU_TILE, ABU_FRAMES * 2 * 4, CPU);
    VDP_loadTileData(fuente_tiles, FUENTE_TILE, FUENTE_TILE_COUNT, CPU);
    palEstilo(p, pal_fondo[PAL_JUEGO]); menuPalSet(PAL0, p);
    palEstilo(p, pal_sprites[PAL_JUEGO]); menuPalSet(PAL1, p);
    palEstilo(p, marcador_palette); menuPalSet(PAL2, p);
    menuFadeFx = opt.modoMD ? waveFx : NULL;
    menuMusica();

    introIni(&in, repetida);
    pantalla(in.paso);
    menuFadeIn();
    menuEsperaSuelta();
    while (in.paso < INTRO_FIN)
    {
        if (menuFrame())
        {
            u16 e = menuPulsado();
            bool tele = in.paso == INTRO_TELEGRAMA1 || in.paso == INTRO_TELEGRAMA2;
            const char *t = tele ? texto(TX_INTRO_TELEGRAMA1 + in.paso - INTRO_TELEGRAMA1) : "";
            u8 ev = introPaso(&in, strlen(t), (e & BUTTON_A) != 0, (e & BUTTON_START) != 0);
            if (ev & INTRO_EV_SALIR) break;
            if (ev & INTRO_EV_LETRA)
            {
                if (in.letra == 0) { memset(tel, ' ', TEL_ANCHO); tel[TEL_ANCHO] = 0; }
                textoDesplaza(tel, TEL_ANCHO, t, in.letra);
                textoPinta(BG_A, 0, TEL_FILA, tel, PAL2);
            }
            if (ev & INTRO_EV_LINEAS)
            {
                u8 n = in.paso - INTRO_CREDITO0;
                for (u8 l = 0; l < 3; l++)
                    textoPinta(BG_A, (n & 1) ? CRED_COL_IZQ : CRED_COL, CRED_FILA + l, textoCredito(n, l), PAL2);
            }
            if (ev & INTRO_EV_PASO)
            {
                if (introFunde(in.paso))
                {
                    menuFadeOut();
                    if (in.paso >= INTRO_FIN) break;
                    pantalla(in.paso);
                    menuFadeIn();
                }
                else VDP_clearTileMapRect(BG_A, 0, TEL_FILA, ROOM_W, 1);
                menuEsperaSuelta();         /* A mantenido (o pulsado en el fundido) no encadena pantallas */
            }
        }
        abuPinta(&in);
        VDP_setHorizontalScroll(BG_B, introTiembla(&in) ? -8 : 0);     /* Terremoto */
    }
    menuFadeOut();                          /* si ya esta en negro (final natural), no hace nada */
    menuLimpia();
    menuFadeFx = NULL;
}
