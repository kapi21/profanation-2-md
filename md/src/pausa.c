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
#define OPCION_Y    23                      /* las dos opciones: filas 23 y 25 */
#define PREGUNTA_Y  21                      /* debajo del mapa (filas 3-20) */
#define SND_SELECCION 7                     /* Toca_FX de la seleccion, como en menus.c */

_Static_assert(MAPA_TILES_MAX <= MALOS_TILE_COUNT, "el mapa no cabe en los tiles de los enemigos");

static const u8 ZONA_TX[4] = {TX_TEMPLO, TX_SELVA, TX_HIELO, TX_FUEGO};

static void centrado(u8 fila, const char *s) { textoPinta(BG_A, PX + textoCentro(s), fila, s, PAL2); }

static void cursorPinta(u8 tx, u8 i, bool si)  /* dos columnas a la izquierda del texto de la opcion i (0 o 1) */
{
    textoPinta(BG_A, PX + textoCentro(texto(tx)) - 2, OPCION_Y + 2 * i, si ? "-" : " ", PAL2);
}

/* Las dos opciones (continuar / salir al menu) o la confirmacion (seguro?: no / si), con el cursor en sel */
static void opcionesPinta(bool confirma, const u8 tx[2], u8 sel)
{
    VDP_clearTileMapRect(BG_A, PX, PREGUNTA_Y, 32, 28 - PREGUNTA_Y);
    if (confirma) centrado(PREGUNTA_Y, texto(TX_SEGURO));
    for (u8 i = 0; i < 2; i++) centrado(OPCION_Y + 2 * i, texto(tx[i]));
    cursorPinta(tx[sel], sel, TRUE);
}

/* El mapa ya compuesto en buf (an x al tiles): a la VRAM y centrado en su hueco */
static void mapaPinta(const u32 *buf, u8 an, u8 al)
{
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
    u8 an, al;                              /* componer tarda varios cuadros: antes de quitar nada de la pantalla */
    mapaCompone(zona, sala, variante, todas, buf, &an, &al);

    VDP_resetSprites();
    VDP_updateSprites(1, DMA);
    VDP_clearTileMapRect(BG_A, PX, 0, 32, 28);
    VDP_clearTileMapRect(BG_B, PX, 0, 32, 28);
    mapaPinta(buf, an, al);
    centrado(TITULO_Y, texto(ZONA_TX[zona]));
    static const u8 OPCIONES[2] = {TX_CONTINUAR, TX_SALIR_MENU}, CONFIRMA[2] = {TX_NO, TX_SI};
    bool confirma = FALSE;
    u8 sel = 0;
    opcionesPinta(confirma, OPCIONES, sel);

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
#ifdef TEST_PAUSA_SALIR                     /* mando simulado: salir al menu, confirmacion y (2) si */
        e = cuadros == 40 ? BUTTON_DOWN : cuadros == 60 ? BUTTON_A : 0;
        if (TEST_PAUSA_SALIR == 2) e |= cuadros == 120 ? BUTTON_DOWN : cuadros == 140 ? BUTTON_A : 0;
#endif
        const u8 *tx = confirma ? CONFIRMA : OPCIONES;
        if (e & (BUTTON_UP | BUTTON_DOWN))  /* solo se redibuja el cursor */
        {
            cursorPinta(tx[sel], sel, FALSE);
            sel ^= 1;
            cursorPinta(tx[sel], sel, TRUE);
            fxPlay(SND_SELECCION);
        }
        else if (e & (BUTTON_B | BUTTON_C | BUTTON_START))
        {
            if (!confirma) break;           /* continuar */
            confirma = FALSE;               /* en la confirmacion: volver atras */
            sel = 1;
            opcionesPinta(confirma, OPCIONES, sel);
            fxPlay(SND_SELECCION);
        }
        else if (e & BUTTON_A)
        {
            if (!confirma && sel == 0) break;
            if (confirma && sel == 1)       /* si: se pierde la partida; a negro y fuera, sin restaurar la vista */
            {
                fxPlay(SND_SELECCION);
                PAL_fadeOutAll(8, FALSE);
                MEM_free(buf);
                return PAUSA_SALIR;
            }
            sel = confirma ? 1 : 0;         /* "no" vuelve a "salir al menu"; la confirmacion empieza en "no" */
            confirma = !confirma;
            opcionesPinta(confirma, confirma ? CONFIRMA : OPCIONES, sel);
            fxPlay(SND_SELECCION);
        }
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
    /* hasta soltar: ni el boton que cierra ni la cruceta (que puede saltar) llegan a Abu */
    while (READ_PAD() & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START | BUTTON_UP | BUTTON_DOWN)) SYS_doVBlankProcess();
    MEM_free(buf);
    SYS_doVBlankProcess();
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    /* con el mapa ya fuera de la vista: es el que usaba estos tiles */
    VDP_loadTileData(malos_tiles, MALO_TILE, MALOS_TILE_COUNT, CPU);
    return PAUSA_SIGUE;
}
