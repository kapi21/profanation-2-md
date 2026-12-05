#include <genesis.h>
#include "test.h"
#include "logic.h"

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

static Ticker blink;
static u16 frames;

int main(bool hardReset)
{
    (void)hardReset;

    msu_drv();

    /* SYS_reset() no pone a cero las estaticas: reiniciar aqui todo el estado */
    frames = 0;
    palDirty = FALSE;

    VDP_setScreenWidth320();
    /* Con H32 (VDP_setScreenWidth256) fijar ademas VDP_setWindowHPos(FALSE, 0) y limpiar la ventana */
    VDP_setWindowHPos(FALSE, 0);
    VDP_clearPlane(WINDOW, TRUE);

    tickerInit(&blink, 30);
    /* La fuente de SGDK pinta con el color 15 */
    static const u16 palA[16] = { [15] = 0xEEE };
    static const u16 palB[16] = { [15] = 0x0EE };
    bool alt = FALSE;
    palSet(palA);

    VDP_drawText("PLANTILLA SGDK - KAPITOSTES", 6, 10);

    while (TRUE)
    {
        u16 pad = READ_PAD();
        if (tickerStep(&blink))
        {
            alt = !alt;
            palSet(alt ? palB : palA);
        }
        char tx[24];
        sprintf(tx, "FRAME %5u PAD %04X", frames, pad);
        VDP_drawText(tx, 6, 12);
        frames++;
#ifdef TEST_LOOP
        frameEnd();
        while (TRUE) SYS_doVBlankProcess();
#endif
        frameEnd();
    }
    return 0;
}
