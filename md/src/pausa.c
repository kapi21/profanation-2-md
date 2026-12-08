#include <genesis.h>
#include "pausa.h"
#include "mapa.h"
#include "menus.h"
#include "textos.h"
#include "sound.h"
#include "vram.h"
#include "test.h"

/* La pantalla se dibuja en las columnas 32-63 de los planos A y B (miden 64) y se ensena moviendo el scroll horizontal
   256 pixeles: lo que hay en pantalla (sala, puertas abiertas, marcador) no se toca. Los tiles del mapa van encima de
   los de los enemigos, que no se ven (sin sprites) y se recargan al cerrar. */

#define PX          32                      /* primera columna de la pantalla de pausa */
#define TITULO_Y    1
#define MAPA_Y      3
#define MAPA_ALTO   19                      /* filas 3-21 */
#define OPCION_Y    23
#define SND_SELECCION 7                     /* Toca_FX de la seleccion, como en menus.c */

_Static_assert(MAPA_TILES_MAX <= MALOS_TILE_COUNT, "el mapa no cabe en los tiles de los enemigos");

static const u8 ZONA_TX[4] = {TX_TEMPLO, TX_SELVA, TX_HIELO, TX_FUEGO};

static void centrado(u8 fila, const char *s) { textoPinta(BG_A, PX + textoCentro(s), fila, s, PAL2); }

static void mapaPinta(u8 zona, u8 sala, u8 variante, bool todas, u32 *buf)
{
    u8 an, al;
    mapaCompone(zona, sala, variante, todas, buf, &an, &al);
    VDP_loadTileData(buf, MALO_TILE, an * al, CPU);
    u8 col = PX + (32 - an) / 2, fila = MAPA_Y + (MAPA_ALTO - al) / 2;
    for (u8 f = 0; f < al; f++)
    {
        u16 row[32];
        for (u8 c = 0; c < an; c++) row[c] = TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, MALO_TILE + f * an + c);
        VDP_setTileMapDataRow(BG_A, row, fila + f, col, an, CPU);
    }
}

u8 pausaMenu(u8 sala, u8 variante, bool todas)
{
    u8 zona = mapaZona(sala);
    if (zona == MAPA_NO_ZONA) return PAUSA_SIGUE;
    u32 *buf = MEM_alloc(MAPA_TILES_MAX * 32);
    if (!buf) return PAUSA_SIGUE;

    VDP_resetSprites();
    VDP_updateSprites(1, DMA);
    VDP_clearTileMapRect(BG_A, PX, 0, 32, 28);
    VDP_clearTileMapRect(BG_B, PX, 0, 32, 28);
    mapaPinta(zona, sala, variante, todas, buf);
    centrado(TITULO_Y, texto(ZONA_TX[zona]));
    const char *s = texto(TX_CONTINUAR);
    centrado(OPCION_Y, s);
    textoPinta(BG_A, PX + textoCentro(s) - 2, OPCION_Y, "-", PAL2);

    /* PAL3: colores del mapa (MAPA_C_*), segun la opcion de colores */
    static u16 pal[16];
    static const u16 MAPA_PAL[16] = {
        0, RGB24_TO_VDPCOLOR(0x202048), RGB24_TO_VDPCOLOR(0xC88C3C), RGB24_TO_VDPCOLOR(0xE03020),
        RGB24_TO_VDPCOLOR(0xFFFFFF),
    };
    palEstilo(pal, MAPA_PAL);
    PAL_setColors(48, pal, 16, DMA_QUEUE);
    SYS_doVBlankProcess();
    VDP_setHorizontalScroll(BG_A, -256);
    VDP_setHorizontalScroll(BG_B, -256);
    fxPlay(SND_SELECCION);

    static u16 marco;                       /* static: la DMA se hace en el vblank */
    u16 padAnt = 0xFFFF;                    /* lo que venga pulsado de la partida no cuenta */
    u8 cuadros = 0;
    while (TRUE)
    {
        u16 pad = READ_PAD(), e = pad & ~padAnt;
        padAnt = pad;
        if (e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) break;
#ifdef TEST_PAUSA_CIERRA
        if (cuadros == 150) break;
#endif
        if (!(++cuadros & 15))              /* el marco de la sala actual parpadea */
        {
            marco = (cuadros & 16) ? 0 : pal[MAPA_C_MARCO];
            PAL_setColors(48 + MAPA_C_MARCO, &marco, 1, DMA_QUEUE);
        }
        SYS_doVBlankProcess();
    }

    fxPlay(SND_SELECCION);
    /* hasta soltar: el boton que cierra no hace saltar a Abu */
    while (READ_PAD() & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) SYS_doVBlankProcess();
    VDP_loadTileData(malos_tiles, MALO_TILE, MALOS_TILE_COUNT, CPU);
    MEM_free(buf);
    SYS_doVBlankProcess();
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    return PAUSA_SIGUE;
}
