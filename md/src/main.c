#include <genesis.h>
#include "test.h"
#include "room_data.h"

/* Profanation 2 MD - prototipo 1, paso 2: la primera pantalla del templo, fija.

   Pantalla H32 (256x224). La zona de juego del original son 128x128 pixeles de modo 0 (doble de ancho): 256x128 en la
   MD, 32x16 tiles. Va en el plano B a partir de la fila de tiles 2 (16 lineas de borde arriba); debajo ira el marcador
   (8 filas). Datos: md/src/room_data.c, generado por tools/export_md_room.py (fuera de git). */

#define ROOM_Y      2       /* fila de tiles donde empieza la zona de juego */

/* Driver MSU-MD de Krikzz (src/msu_drv.s, MIT): 0 = hay MSU-MD. Se llama siempre, aunque no haya musica en CD:
   con el driver arrancado, la Mega EverDrive Pro sigue atendiendo el USB y megalink carga una ROM nueva
   con el juego en marcha. Comprobar que msu_drv aparece en out/symbol.txt. */
extern u16 msu_drv(void);

/* Paletas: escribir la CRAM solo justo despues del vblank (con el haz dibujando salen puntos en consola real) */
static u16 palPending[16];
static bool palDirty;

static void palSet(const u16 *pal)
{
    memcpy(palPending, pal, sizeof(palPending));
    palDirty = TRUE;
}

static void frameEnd(void)
{
    SYS_doVBlankProcess();
    if (palDirty)
    {
        PAL_setPalette(PAL0, palPending, CPU);
        palDirty = FALSE;
    }
}

/* Pinta la pantalla r (indice en room_data) en el plano B */
static void roomDraw(u16 r)
{
    static u16 row[ROOM_W];             /* static: la DMA del plano se hace despues */
    const u16 *map = room_maps[r];
    for (u16 y = 0; y < ROOM_H; y++)
    {
        for (u16 x = 0; x < ROOM_W; x++)
        {
            u16 v = map[y * ROOM_W + x];
            row[x] = TILE_ATTR_FULL(PAL0, FALSE, FALSE, (v & 0x800) != 0, TILE_USER_INDEX + (v & 0x7FF));
        }
        VDP_setTileMapDataRow(BG_B, row, ROOM_Y + y, 0, ROOM_W, CPU);
    }
}

int main(bool hardReset)
{
    (void)hardReset;

    msu_drv();

    /* SYS_reset() no pone a cero las estaticas: reiniciar aqui todo el estado */
    palDirty = FALSE;

    VDP_setScreenWidth256();
    VDP_setWindowHPos(FALSE, 0);
    VDP_clearPlane(WINDOW, TRUE);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);          /* PAL0[0] = negro (tinta 15 del original, ver export_md_room.py) */

    VDP_loadTileData(room_tiles, TILE_USER_INDEX, ROOM_TILE_COUNT, CPU);
    roomDraw(0);
    palSet(room_palette);

    while (TRUE)
    {
        (void)READ_PAD();
        frameEnd();
    }
    return 0;
}
