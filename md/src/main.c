#include <genesis.h>
#include "test.h"
#include "room_data.h"
#include "abu_data.h"
#include "marcador_data.h"
#include "prota.h"
#include "objetos.h"
#include "malos.h"
#include "malos_data.h"
#include "statics_data.h"
#include "sound.h"
#include "opciones.h"
#include "textos.h"
#include "fuente_data.h"
#include "vram.h"
#include "menus.h"
#include "mapa.h"
#include "pausa.h"
#ifdef TEST_SONIDO
void pruebaSonido(void);
#endif

/* Profanation 2 MD - prototipo 1, paso 5: la primera pantalla del templo con Abu moviéndose (md/src/prota.c).

   Pantalla H32 (256x224). La zona de juego del original son 128x128 pixeles de modo 0 (doble de ancho): 256x128 en la
   MD, 32x16 tiles, en el plano B a partir de la fila de tiles 2 (debajo, el marcador). Abu es el sprite 0 del VDP
   (16x16, PAL1). El marcador (imagen de 32x8 tiles con el logo, el icono de Abu y el rollo de los objetos, sin objetos
   todavia) va en el plano A debajo, con PAL2 y las vidas en su casilla. Datos: room_data.c, abu_data.c y marcador_data.c
   (tools/export_md_*.py), fuera de git.

   Ritmo: la logica va a 50 cuadros por segundo como el original (protaUpdate una vez por cuadro; el prota da un paso
   cada 3). En NTSC (60 Hz) se salta un cuadro de cada 6.

   Mando -> TECLADO0 del original: B (y arriba en modo CPC) = JOY_UP (salto largo), A (y abajo en modo CPC) = JOY_DOWN
   (salto corto), izquierda y
   derecha = JOY_LEFT/JOY_RIGHT. Start (al soltarlo) o C = pausa con el mapa (pausa.c); Start mantenido 3 s, modo
   desarrollo (ver devMode). Botones, cruceta y colores: pantalla de opciones (menus.c). */

/* Driver MSU-MD de Krikzz (src/msu_drv.s, MIT): 0 = hay MSU-MD. Se llama siempre, aunque no haya musica en CD:
   con el driver arrancado, la Mega EverDrive Pro sigue atendiendo el USB y megalink carga una ROM nueva
   con el juego en marcha. Comprobar que msu_drv aparece en out/symbol.txt. */
extern u16 msu_drv(void);

/* ---------------------------------------------------------------- paletas */

/* Escribir la CRAM solo justo despues del vblank (con el haz dibujando salen puntos en consola real) */
static u8 palPending;                       /* paleta (PAL_*) por poner; 255 = ninguna */
static bool pal2Pending;                    /* PAL2 (marcador): una vez, no se toca en los fundidos */

static u8 palActual;                        /* ultima paleta (PAL_*) pedida: para repintarla al cambiar de modo */

static void palSet(u8 n) { palPending = n; palActual = n; }

static void frameEnd(void)
{
    SYS_doVBlankProcess();
    if (mundo.fx) { fxPlay(mundo.fx); mundo.fx = 0; }      /* Toca_FX: el efecto pedido por la logica */
    if (palPending != 255)
    {
        u16 p[16];
        palEstilo(p, pal_fondo[palPending]);
        PAL_setPalette(PAL0, p, CPU);
        palEstilo(p, pal_sprites[palPending]);
        PAL_setPalette(PAL1, p, CPU);
        palPending = 255;
    }
    if (pal2Pending)
    {
        u16 p[16];
        palEstilo(p, marcador_palette);
        PAL_setPalette(PAL2, p, CPU);
        pal2Pending = FALSE;
    }
}

/* Fundido de entrada (fadein, H Pantallas-Tiles.asm): TINTAS_NEGRO, TINTAS_JUEGO4..1, TINTAS_JUEGO, con una espera
   corta entre pasos (espera_mucho, unos 27 ms). Cuadros por paso medidos en el emulador, aproximados. */
static const u8 FADE_PASOS[] = {PAL_NEGRO, 2, 3, 4, 5, PAL_JUEGO};
static const u8 FADE_CUADROS[] = {2, 1, 2, 1, 2, 0};

/* ---------------------------------------------------------------- pantalla */

static u16 bgMap[ROOM_W * ROOM_H];          /* copia del plano B de la zona de juego (valores de room_maps) */

static void roomDraw(u16 r)
{
    static u16 row[ROOM_W];                 /* static: la DMA del plano se hace despues */
    const u16 *map = room_maps[r];
    for (u16 y = 0; y < ROOM_H; y++)
    {
        for (u16 x = 0; x < ROOM_W; x++)
        {
            u16 v = map[y * ROOM_W + x];
            bgMap[y * ROOM_W + x] = v;
            row[x] = TILE_ATTR_FULL(PAL0, FALSE, FALSE, (v & 0x800) != 0, TILE_USER_INDEX + (v & 0x7FF));
        }
        VDP_setTileMapDataRow(BG_B, row, ROOM_Y + y, 0, ROOM_W, CPU);
    }
}

/* Tile de un objeto (objetos.c) en la zona de juego, sobre la pantalla (plano B) */
static void objTile(u8 col, u8 fila, u16 v)
{
    if (col < ROOM_W && fila < ROOM_H) bgMap[fila * ROOM_W + col] = v;
    VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, FALSE, FALSE, (v & 0x800) != 0, TILE_USER_INDEX + (v & 0x7FF)),
                     col, ROOM_Y + fila);
}

/* Tile de un objeto en el marcador (plano A, con PAL2: las tintas del marcador, como Pinta_Supertile_Marcador_HL) */
static void objTileMarcador(u8 col, u8 fila, u16 v)
{
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL2, FALSE, FALSE, (v & 0x800) != 0, TILE_USER_INDEX + (v & 0x7FF)),
                     col, MARC_Y + fila);
}

/* Marcador: imagen fija en el plano A. La casilla de las vidas lleva el digito (marcador_map ya trae el de 9). */
static u8 vidasPintadas;

static void marcadorVidas(u8 vidas)
{
    vidasPintadas = vidas;
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, MARC_TILE + vidas),
                     MARCADOR_VIDAS_COL, MARC_Y + MARCADOR_VIDAS_FILA);
}

static void marcadorDraw(void)
{
    static u16 row[MARCADOR_W];
    for (u16 y = 0; y < MARCADOR_H; y++)
    {
        for (u16 x = 0; x < MARCADOR_W; x++)
            row[x] = TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, MARC_TILE + marcador_map[y * MARCADOR_W + x]);
        VDP_setTileMapDataRow(BG_A, row, MARC_Y + y, 0, MARCADOR_W, CPU);
    }
    pal2Pending = TRUE;
}

/* Indicador de modo («MODO CPC» / «MODO MD») con la tipografia del juego, en la fila 26: justo debajo del marcador, en el
   borde de abajo, donde no tapa nada. PAL2, como el marcador, asi que sigue la paleta del modo. */
#define MODO_Y      TEXTO_Y
#define MODO_X      12

static void textoA(u8 col, u8 fila, const char *s) { textoPinta(BG_A, col, fila, s, PAL2); }


/* Modo desarrollo (extra de la MD, no esta en el original): START mantenido 3 segundos lo activa o lo quita.
   - God mode: las durezas que matan son pared (mundo.invulnerable, ver prota.c) y los enemigos no matan.
   - START + izquierda/derecha: pantalla anterior/siguiente de las exportadas. Abu entra por arriba en la misma X.
   - Indicador en la fila de abajo (la del modo CPC/MD): «DEV» a la izquierda y «PANT nn» a la derecha.
   Mientras START esta pulsado el juego se para; la pausa se hace al soltarlo, si no se ha usado para otra cosa. */
static bool devMode;
static u8 roomActual;                       /* indice en room_data de la pantalla actual */
#define DEV_X       1
#define PANT_X      24

static void devDraw(void)
{
    char pant[8] = "pant 00";
    u8 n = room_numbers[roomActual];
    pant[5] = '0' + n / 10;
    pant[6] = '0' + n % 10;
    textoA(DEV_X, MODO_Y, devMode ? "dev" : "   ");
    textoA(PANT_X, MODO_Y, devMode ? pant : "       ");
}

#ifdef TEST_PUZ2
/* Depuracion de los puzles 2 y 3: variante, tramas (temp_puzzle11-14) y solucion, como digitos en la fila de abajo */
static void puz2Debug(void)
{
    static u16 d[10];
    u8 v = obj.variante & 3;
    d[0] = TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, MARC_TILE + v);
    d[1] = TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, FUENTE_TILE + textoTile(' '));
    for (u8 i = 0; i < 4; i++)
    {
        bool p3 = room_numbers[roomActual] == 39;
        d[2 + i] = TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, MARC_TILE + (p3 ? obj.temp_puzzle3[i] : obj.temp_puzzle2[i]) % 10);
        d[6 + i] = TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, MARC_TILE + (p3 ? objeto_puzzle21[v][i] : objeto_puzzle11[v][i]));
    }
    VDP_setTileMapDataRow(BG_A, d, MODO_Y, 10, 10, CPU);
}
#endif

/* Opciones en la SRAM del cartucho (cabecera con "RA"): bloque PRF2 (opciones.c) en los bytes 16-31. El bloque viejo
   PRF1 (bytes 0-5: marca, el modo del boton C y su complemento) solo se lee para migrar el modo a colores + cruceta.
   En la EverDrive, volver al menu con reset antes de apagar para que se escriba en la SD. */
#define SRAM_PRF1   0x50524631UL
#define SRAM_PRF2   16

/* Ajustes de los efectos (editor de sonido): bloque SFX1 (fxajuste.c) en los bytes 32-79 */
#define SRAM_SFX1   32

void fxaCarga(void)
{
    u8 buf[FXA_SRAM_BYTES];
    SRAM_enableRO();
    for (u8 i = 0; i < FXA_SRAM_BYTES; i++) buf[i] = SRAM_readByte(SRAM_SFX1 + i);
    SRAM_disable();
    fxaLee(fxAjustes, buf, fxPatch);
}

void fxaGuarda(void)
{
    u8 buf[FXA_SRAM_BYTES];
    fxaEscribe(fxAjustes, buf);
    SRAM_enable();
    for (u8 i = 0; i < FXA_SRAM_BYTES; i++) SRAM_writeByte(SRAM_SFX1 + i, buf[i]);
    SRAM_disable();
}

static void opCarga(void)
{
    u8 buf[OP_SRAM_BYTES];
    SRAM_enableRO();
    for (u8 i = 0; i < OP_SRAM_BYTES; i++) buf[i] = SRAM_readByte(SRAM_PRF2 + i);
    if (!opLee(&opt, buf) && SRAM_readLong(0) == SRAM_PRF1 && (u8)(SRAM_readByte(4) ^ SRAM_readByte(5)) == 0xFF &&
        SRAM_readByte(4) <= 1)
        opMigraPrf1(&opt, SRAM_readByte(4));
    SRAM_disable();
}

void opGuarda(void)
{
    u8 buf[OP_SRAM_BYTES];
    opEscribe(&opt, buf);
    SRAM_enable();
    for (u8 i = 0; i < OP_SRAM_BYTES; i++) SRAM_writeByte(SRAM_PRF2 + i, buf[i]);
    SRAM_disable();
}

/* Marca de «intro vista» (opciones.c) en los bytes 8-11: la primera vez que se arranca sale la intro entera */
#define SRAM_INTRO  8
/* Marca de «final visto» en los bytes 12-15 (libres entre INTR y PRF2) */
#define SRAM_FINAL  12

static bool introYaVista(void)
{
    u8 buf[INTRO_SRAM_BYTES];
    SRAM_enableRO();
    for (u8 i = 0; i < INTRO_SRAM_BYTES; i++) buf[i] = SRAM_readByte(SRAM_INTRO + i);
    SRAM_disable();
    return introVista(buf);
}

static void introGuarda(void)
{
    u8 buf[INTRO_SRAM_BYTES];
    introMarca(buf);
    SRAM_enable();
    for (u8 i = 0; i < INTRO_SRAM_BYTES; i++) SRAM_writeByte(SRAM_INTRO + i, buf[i]);
    SRAM_disable();
}

bool finalDesbloqueado(void)
{
    u8 buf[FINAL_SRAM_BYTES];
    SRAM_enableRO();
    for (u8 i = 0; i < FINAL_SRAM_BYTES; i++) buf[i] = SRAM_readByte(SRAM_FINAL + i);
    SRAM_disable();
    return finalVista(buf);
}

static void finalGuarda(void)
{
    u8 buf[FINAL_SRAM_BYTES];
    finalMarca(buf);
    SRAM_enable();
    for (u8 i = 0; i < FINAL_SRAM_BYTES; i++) SRAM_writeByte(SRAM_FINAL + i, buf[i]);
    SRAM_disable();
}

/* ---------------------------------------------------------------- prota */

static Prota protaBck;                      /* Bck_Sprite0 / Rst_Sprite0 */

/* Inicializa_Sprite del prota (H Ppal.asm): (y,x) = (0,8), DSPR_PROTA_ANDAR con 7 frames, 4x16, mirando a la
   derecha, sin camino y CHECKS a 0. Luego Bck_Sprite0 y 9 vidas. */
static void protaInit(void)
{
    memset(&prota, 0, sizeof(prota));
    prota.id = 0;
    prota.x = prota.antx = 8;
    prota.y = prota.anty = 0;
    prota.dspr = DSPR_ANDAR;
    prota.spr = 7;
    prota.spr_a = 0;
    prota.ancho = 4;
    prota.alto = 16;
    prota.mirada = DERECHA;
    prota.path = NULL;
    prota.checks = 0;
    protaBck = prota;
    prota.vidas = 9;

    memset(&mundo, 0, sizeof(mundo));
    mundo.dificultad = 2;
    mundo.durezas = room_durezas[0];
    memcpy(mundo.nav, room_nav[0], 4);
}

/* Rst_Sprite0: vuelve la posicion y la animacion de la copia (las CHECKS y la mirada se quedan) */
static void protaRestaura(void)
{
    prota.id = protaBck.id;
    prota.ancho = protaBck.ancho;
    prota.alto = protaBck.alto;
    prota.x = protaBck.x;
    prota.y = protaBck.y;
    prota.dspr = protaBck.dspr;
    prota.spr = protaBck.spr;
    prota.spr_a = protaBck.spr_a;
}

static void protaDraw(bool visible)
{
    if (!visible)
    {
        VDP_setSpriteFull(0, -32, -32, SPRITE_SIZE(2, 2), 0, 1);
        return;
    }
    u16 f = 0;
    if (prota.dspr < DSPR_NUM) f = abu_anim[prota.dspr][prota.spr_a];
    if (prota.mirada == IZQUIERDA) f += ABU_FRAMES;
    VDP_setSpriteFull(0, prota.x * 4, ROOM_Y * 8 + prota.y, SPRITE_SIZE(2, 2),
                      TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, ABU_TILE + f * 4), 1);
}

/* Enemigos: sprites 1-6 del VDP (SPRITE1-6), detras de Abu. Piedra y patrulla (PAL1 como en el original: la tinta
   0 transparente; el tamano depende del fotograma). La piedra desaparece al acabar de caer. */
void malosDraw(void)
{
    for (u8 i = 0; i < NUMERO_MALOS; i++)
    {
        const Malo *m = &malos[i];
        u8 link = (i + 1 < NUMERO_MALOS) ? i + 2 : 0;
        if (!m->visible)
        {
            VDP_setSpriteFull(i + 1, -32, -32, SPRITE_SIZE(3, 2), 0, link);
            continue;
        }
        u8 f = maloFrame(m);
        VDP_setSpriteFull(i + 1, m->x * 4, ROOM_Y * 8 + m->y, SPRITE_SIZE(malo_frame_w[f], malo_frame_h[f]),
                          TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, MALO_TILE + malo_frame_tile[f]), link);
    }
}

/* ---------------------------------------------------------------- juego */

/* Muerte (myInt2 + Pinta_Pantalla con CHECK_MUERTE): Rst_Sprite0, una vida menos, tintas blancas mientras se
   repinta la pantalla (unos 11 cuadros medidos en el emulador), fadein y el prota vuelve a la posicion de la copia
   con CHECKS a 0. Si no quedan vidas el original va al final (OUTTRO); aqui, de momento, vuelven a ser 9.

   Cambio de pantalla (CHECK_CAMBIO sin muerte; Update_Prota ya ha puesto la X/Y de entrada y Pantalla_Siguiente):
   Pinta_Pantalla hace fadeout (TINTAS_JUEGO1..4 y negro), pinta la pantalla nueva, Bck_Sprite0 (la posicion de entrada
   pasa a ser la de reaparicion), quita CHECK_CAMBIO y hace fadein. Las CHECKS restantes (caer, andar...) se quedan. */
enum { JUGANDO, BLANCO, SALIENDO, FUNDIDO };
static u8 estado, fase, cuenta;
static bool porMuerte;                      /* el fundido en curso es el de una muerte (CHECKS a 0 al acabar) */
static const u8 FADE_SALE[] = {5, 4, 3, 2, PAL_NEGRO};   /* TINTAS_JUEGO1..4, negro */

/* Puzle de colores de las pantallas 4, 8, 9 y 11 (Inicializa_tramas_aleatorias): una de 4 combinaciones elegida al
   empezar la partida con Pas_Interrupcion & 3, o sea el cuadro en que se pulsa empezar en el menu: aqui, vtimer & 3 al
   elegir JUGAR. En los modos de prueba sin titulo, el cuadro de la primera pulsacion del mando. */
static u8 variante;
static bool sorteado;

/* Indice en room_data de una pantalla del original (si no esta exportada, la actual). Las pantallas con puzle al azar
   estan 4 veces (room_variante): se coge la de la variante sorteada. */
static u8 roomBusca(u8 numero)              /* 255 = no exportada */
{
    for (u8 i = 0; i < ROOM_COUNT; i++)
        if (room_numbers[i] == numero && (room_variante[i] == ROOM_SIN_VARIANTE || room_variante[i] == variante))
            return i;
    return 255;
}

static u8 roomIndice(u8 numero)
{
    u8 i = roomBusca(numero);
    return i == 255 ? roomActual : i;
}

/* Pinta_Pantalla hasta los objetos: pantalla r de room_data, durezas a RAM (los objetos las cambian), objetos con sus
   constructores y salidas */
static void salaPinta(u8 r)
{
    roomDraw(r);
    objCargaSala(room_numbers[r], room_durezas[r]);
    mundo.durezas = obj.durezas;
    malosCargaSala(room_numbers[r]);        /* Coge_Supersprites */
    mapaVisita(room_numbers[r]);            /* mapa de la pausa (salaSE no pasa por aqui: solo ensena) */
    memcpy(mundo.nav, room_nav[r], 4);
}

/* ---------------------------------------------------------------- puertas (Scroll_Puerta, Pinta_Pantalla_SE) */

/* Mientras el original abre una puerta, el juego se para (todo pasa dentro de la rutina, con las interrupciones de los
   sprites desactivadas: SEMAFORO_SPR_INT = #FE). Aqui igual: estas rutinas esperan cuadros ellas mismas. */
static bool spritesOcultos;                 /* durante el repintado de una pantalla, sin prota ni enemigos */

static void cuadro(void)
{
    protaDraw(!spritesOcultos);
    if (spritesOcultos)
        for (u8 i = 0; i < NUMERO_MALOS; i++)
            VDP_setSpriteFull(i + 1, -32, -32, SPRITE_SIZE(3, 2), 0, (i + 1 < NUMERO_MALOS) ? i + 2 : 0);
    else
        malosDraw();
    VDP_updateSprites(1 + NUMERO_MALOS, DMA);
    frameEnd();
}

static void esperaCuadros(u8 n) { while (n--) cuadro(); }

static void fadeinBloq(void)                /* fadein: no hace nada si ya esta con TINTAS_JUEGO */
{
    if (palActual == PAL_JUEGO) return;
    for (u8 f = 0; f < sizeof(FADE_PASOS); f++) { palSet(FADE_PASOS[f]); esperaCuadros(FADE_CUADROS[f] + 1); }
}

static void fadeoutBloq(void)               /* fadeout: no hace nada si ya esta en negro */
{
    if (palActual == PAL_NEGRO) return;
    for (u8 f = 0; f < sizeof(FADE_SALE); f++) { palSet(FADE_SALE[f]); esperaCuadros(FADE_CUADROS[f] + 1); }
}

/* Scroll_Puerta en pantalla: fundido de entrada si hace falta, SND_ABRIR y la puerta sube una linea por paso (alto*8-1
   pasos) dentro de su bloque (TAG tiles de ancho). Cada paso del original copia d lineas y en cada una cambia el
   desplazamiento del CRTC (Offset_Terremoto: la zona de juego se mueve 8 pixeles a la izquierda): al acabar el paso
   queda movida si d es impar. Entre pasos, espera_mucho: unos 1,6 cuadros por paso (medido en el emulador: 31 pasos en
   49 cuadros). El bloque se dibuja con tiles propios (PUERTA_TILE) hechos en RAM a partir del plano B. */
static bool puertaInstante;                 /* la puerta queda abierta de golpe (fondo del final), sin fundido ni espera */

static void animPuerta(const Static *s)
{
    static u32 lineas[PUERTA_MAX * 8 + 4];  /* filas de pixeles del bloque: nc palabras por linea */
    static u32 tiles[PUERTA_MAX * 8];
    u8 c0 = s->x >> 3, r0 = s->y >> 3;
    u8 nc = s->tag, nr = stile_cab[s->stile] & 15;
    if (c0 + nc > ROOM_W) nc = ROOM_W - c0;
    if (r0 + nr > ROOM_H) nr = ROOM_H - r0;
    if (!nc || !nr || nc * nr > PUERTA_MAX) return;
    if (!puertaInstante) { fadeinBloq(); mundo.fx = 4; }   /* SND_ABRIR (TODO: sonido) */
    for (u8 f = 0; f < nr; f++)
        for (u8 c = 0; c < nc; c++)
        {
            u16 v = bgMap[(r0 + f) * ROOM_W + c0 + c];
            const u32 *t = &room_tiles[(v & 0x7FF) * 8];
            for (u8 l = 0; l < 8; l++)
            {
                u32 w = t[l];
                if (v & 0x800)              /* espejo: los 8 pixeles al reves */
                {
                    u32 r = 0;
                    for (u8 k = 0; k < 8; k++) { r = (r << 4) | (w & 15); w >>= 4; }
                    w = r;
                }
                lineas[(f * 8 + l) * nc + c] = w;
            }
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, PUERTA_TILE + f * nc + c),
                             c0 + c, ROOM_Y + r0 + f);
        }
    u8 alto = nr * 8, acc = 0;
    bool desplazada = FALSE;
    for (u8 d = alto - 1; d > 0; d--)
    {
        objScrollPaso(lineas, nc, d);
        if (puertaInstante && d > 1) continue;
        for (u8 f = 0; f < nr; f++)
            for (u8 c = 0; c < nc; c++)
                for (u8 l = 0; l < 8; l++)
                    tiles[(f * nc + c) * 8 + l] = lineas[(f * 8 + l) * nc + c];
        VDP_loadTileData(tiles, PUERTA_TILE, nr * nc, CPU);
        if (puertaInstante) break;
        if (d & 1) desplazada = !desplazada;
        VDP_setHorizontalScroll(BG_B, desplazada ? -8 : 0);
        acc += 8;                           /* 1,6 cuadros por paso */
        esperaCuadros(acc / 5);
        acc %= 5;
    }
    VDP_setHorizontalScroll(BG_B, 0);       /* Offset_Terremoto a 0 */
}

/* Fondo del final (Final_Trigger): la pantalla 53 como queda al coger la bombona: puerta final abierta (ya subida) y
   sin el objeto final (Borro_Objeto). Para final_md.c: sin fundidos ni sonido. */
void finalFondo53(void)
{
    u8 r = roomBusca(53);
    if (r == 255) return;
    roomDraw(r);
    obj.estado[63] = 0;
    puertaInstante = TRUE;
    objPintaSala(53);
    puertaInstante = FALSE;
    for (u8 i = 0; i < MAX_STATICS; i++)
    {
        const Static *s = &obj.st[i];
        if (s->id == 255 || s->cons != CONS_FINAL) continue;
        u8 cab = stile_cab[s->stile];
        for (u8 f = 0; f < (cab & 15); f++)
            for (u8 c = 0; c < ((cab >> 4) & 7); c++)
                objTile((s->x >> 3) + c, (s->y >> 3) + f, 0);
    }
}

/* Pinta_Pantalla_SE: fundido de salida, la pantalla n sin enemigos ni durezas (sus objetos: si tiene la puerta que se
   acaba de abrir, sube), fundido de entrada. Pas_Interrupcion a 0 al acabar (fin_ppse). */
static void salaSE(u8 n)
{
    if (n == 0xFF) return;
    u8 r = roomBusca(n);
    if (r == 255) return;
    bool ocultos = spritesOcultos;
    fadeoutBloq();
    spritesOcultos = TRUE;
    roomDraw(r);
    objPintaSala(n);
    fadeinBloq();
    spritesOcultos = ocultos;
    mundo.pas_interrupcion = 0;
}

static void bckProta(void) { protaBck = prota; }    /* Bck_Sprite0 */

/* Pinta_Pantalla (con la pantalla ya en negro): sala nueva, sus durezas y salidas, y posicion de reaparicion */
static void cargaSala(void)
{
    roomActual = roomIndice(mundo.pantalla_siguiente);
    spritesOcultos = TRUE;                  /* si hay una puerta abierta, sube con la pantalla sin sprites */
    salaPinta(roomActual);
    spritesOcultos = FALSE;
    protaBck = prota;                       /* Bck_Sprite0 */
    prota.checks &= (u8)~(1 << CHECK_CAMBIO);
    if (devMode) devDraw();                 /* numero de pantalla */
}

/* Modo desarrollo, START + izquierda/derecha: pantalla exportada anterior (dir = -1) o siguiente (+1), dando la vuelta.
   Sin fundido. Abu entra por arriba en la misma X, sin camino y con CHECKS a 0 (cae, como al empezar). */
static void devSalta(s8 dir)
{
    u8 n = room_numbers[roomActual], i = 255;
    for (u16 k = 0; k < 256 && i == 255; k++)
    {
        n = (u8)(n + dir);
        i = roomBusca(n);
    }
    if (i == 255) return;
    roomActual = i;
    salaPinta(roomActual);
    prota.antx = prota.x;
    prota.y = prota.anty = 0;
    prota.path = NULL;
    prota.checks = 0;
    protaBck = prota;                       /* reaparece aqui */
    devDraw();
}

static void empiezaMuerte(void)
{
    protaRestaura();
    mundo.fx = 2;                           /* SND_MUERTE */
    prota.vidas--;                          /* sin vidas: al acabar el blanco, vuelta al titulo (el OUTTRO, mas adelante) */
    palSet(PAL_BLANCO);
    porMuerte = TRUE;
    estado = BLANCO;
    cuenta = 11;
}

static void empiezaCambio(void)
{
    porMuerte = FALSE;
    estado = SALIENDO;
    fase = 0;
    palSet(FADE_SALE[0]);
    cuenta = FADE_CUADROS[0];
}

/* Fin de Pinta_Pantalla (fin_ppse): Pas_Interrupcion a 0 y a jugar; tras una muerte, CHECKS a 0 */
static void finFundido(void)
{
    if (porMuerte) prota.checks = 0;
    mundo.pas_interrupcion = 0;
    estado = JUGANDO;
}

/* Final del original (Final_Trigger) y OUTTRO: la partida sale y main llama a finalShow / outtroShow. */
enum { SIGUE, FIN_SIN_VIDAS, FIN_FINAL, FIN_SALIR };
static u8 finPartida;                       /* SIGUE o como acaba la partida (vuelve al titulo) */

static void logica(u8 tec)
{
    if (mundo.final) { finPartida = FIN_FINAL; return; }
    switch (estado)
    {
    case JUGANDO:
        mundo.teclado0 = tec;
        protaUpdate();
        objTocaObjeto(prota.x, prota.y, prota.ancho, prota.alto);   /* Prota_Toca_Objeto */
        if (malosChoque(room_numbers[roomActual], prota.x, prota.y, prota.ancho, prota.alto) && !mundo.invulnerable)   /* myInt2 */
            prota.checks |= 1 << CHECK_MUERTE;      /* en modo desarrollo (god mode) los enemigos no matan, pero siguen activando las piedras */
        malosUpdate(mundo.pas_interrupcion);                        /* myInt3-5 */
        if (prota.checks & (1 << CHECK_MUERTE)) empiezaMuerte();
        else if (prota.checks & (1 << CHECK_CAMBIO)) empiezaCambio();
        break;
    case SALIENDO:
        if (cuenta) { cuenta--; break; }
        if (++fase < sizeof(FADE_SALE))
        {
            palSet(FADE_SALE[fase]);
            cuenta = FADE_CUADROS[fase];
            break;
        }
        cargaSala();                        /* ya en negro */
        fase = 0;
        cuenta = FADE_CUADROS[0];
        estado = FUNDIDO;
        if (palActual == PAL_JUEGO) finFundido();   /* una puerta abierta ya ha hecho el fadein */
        break;
    case BLANCO:
        malosUpdate(mundo.pas_interrupcion);    /* los enemigos siguen mientras las tintas estan en blanco */
        if (--cuenta == 0 && prota.vidas == 0) { finPartida = FIN_SIN_VIDAS; break; }
        if (cuenta == 0)
        {
            /* muerte_myInt2: Pantalla_Siguiente = la actual y CHECK_CAMBIO: se repinta la pantalla (enemigos y objetos
               desde el principio; los objetos cogidos siguen cogidos) */
            mundo.pantalla_siguiente = room_numbers[roomActual];
            palSet(FADE_PASOS[0]);
            cargaSala();
            fase = 0;
            cuenta = FADE_CUADROS[0];
            estado = FUNDIDO;
            if (palActual == PAL_JUEGO) finFundido();
        }
        break;
    case FUNDIDO:
        if (cuenta) { cuenta--; break; }
        fase++;
        palSet(FADE_PASOS[fase]);
        cuenta = FADE_CUADROS[fase];
        if (FADE_PASOS[fase] == PAL_JUEGO) finFundido();
        break;
    }
    mundo.pas_interrupcion++;               /* salir_myInt5: uno por cuadro */
#ifdef TEST_PUZ2
    puz2Debug();
#endif
}

/* Una partida desde la pantalla sala (numero del original) en (x, y): recarga los tiles de la partida (el menu los pisa),
   objetos, vidas y enemigos desde cero; la variante del puzle de colores ya esta en 'variante'. Devuelve como acaba. */
static u8 partidaJuega(u8 sala, u8 x, u8 y)
{
    palPending = 255;
    pal2Pending = FALSE;
    estado = FUNDIDO;
    porMuerte = TRUE;
    roomActual = 0;
    obj.variante = variante;
    fase = 0;
    cuenta = FADE_CUADROS[0];
    finPartida = SIGUE;

    SYS_doVBlankProcess();
    static const u16 NEGRO[64];
    PAL_setColors(0, NEGRO, 64, CPU);       /* desde el menu: todo en negro mientras se carga */
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_resetSprites();
    VDP_updateSprites(1, CPU);
    VDP_loadTileData(room_tiles, TILE_USER_INDEX, ROOM_TILE_COUNT, CPU);
    VDP_loadTileData(abu_tiles, ABU_TILE, ABU_FRAMES * 2 * 4, CPU);
    VDP_loadTileData(marcador_tiles, MARC_TILE, MARCADOR_TILE_COUNT, CPU);
    VDP_loadTileData(malos_tiles, MALO_TILE, MALOS_TILE_COUNT, CPU);
    VDP_loadTileData(fuente_tiles, FUENTE_TILE, FUENTE_TILE_COUNT, CPU);
    spritesOcultos = FALSE;
    marcadorDraw();
    objNuevaPartida();                      /* despues del marcador: pinta los huecos de los objetos */
    obj.zonas_liberadas = opt.zonas;        /* Zonas_Liberadas no se borra al empezar (y se guarda en la SRAM) */
#ifdef TEST_FINAL
    obj.estado[63] = 0;                     /* la puerta final ya abierta: se ve el objeto final de la pantalla 53 */
#endif
#ifdef TEST_LLAVES                          /* pruebas: las llaves de la zona 1 ya cogidas (las tramas abren) */
    obj.estado[0] = obj.estado[2] = obj.estado[4] = obj.estado[8] = 0;
#endif
    protaInit();
#ifdef TEST_VIDAS1                          /* pruebas: una sola vida (sin vidas vuelve al titulo) */
    prota.vidas = 1;
#endif
#ifdef TEST_DEV
    devMode = TRUE;
#else
    devMode = FALSE;
#endif
    mundo.invulnerable = devMode;
    roomActual = roomIndice(sala);
    mapaNueva();
    salaPinta(roomActual);
    prota.x = prota.antx = x;
    prota.y = prota.anty = y;
    protaBck = prota;
    marcadorVidas(prota.vidas);
    devDraw();
    palSet(PAL_NEGRO);                     /* la partida empieza con el fadein de Pinta_Pantalla */
#ifdef TEST_SONG_MENU                      /* pruebas: la musica del menu en la partida */
    songPlay(&song_menu);
#else
    songPlay(&song_ingame);                /* SNG_INGAME */
#endif

    u16 padAnt = 0xFFFF;                    /* lo que venga pulsado del menu no cuenta como pulsacion nueva */
#if defined(TEST_PAUSA) || defined(TEST_PAUSA_SALIR)
    u8 testPausa = 100;                     /* abre la pausa sola a los 2 s de partida */
#endif
    u8 ciclo = 0;
    u8 startCuenta = 0;                     /* cuadros con START pulsado */
    bool startUsado = TRUE;                 /* START se ha usado para el modo desarrollo: al soltarlo no pausa */
    const u8 DEV_CUADROS = IS_PAL_SYSTEM ? 150 : 180;   /* 3 segundos */
    while (finPartida == SIGUE)
    {
        u16 pad = READ_PAD();
        if (!sorteado && pad) { variante = vtimer & 3; sorteado = TRUE; obj.variante = variante; }   /* puzle de colores (ver variante) */
        bool pidePausa = (pad & BUTTON_C) && !(padAnt & BUTTON_C);
        if (pad & BUTTON_START)             /* START: pausa al soltar; 3 s = modo desarrollo; ver devMode */
        {
            if (!(padAnt & BUTTON_START)) { startCuenta = 0; startUsado = FALSE; }
            if (startCuenta < 255) startCuenta++;
            if (startCuenta == DEV_CUADROS)
            {
                devMode = !devMode;
                mundo.invulnerable = devMode;
                devDraw();
                startUsado = TRUE;
            }
            if (devMode && estado == JUGANDO)
            {
                if ((pad & BUTTON_RIGHT) && !(padAnt & BUTTON_RIGHT)) { devSalta(1); startUsado = TRUE; }
                if ((pad & BUTTON_LEFT) && !(padAnt & BUTTON_LEFT)) { devSalta(-1); startUsado = TRUE; }
            }
        }
        else if ((padAnt & BUTTON_START) && !startUsado) pidePausa = TRUE;
        padAnt = pad;
#if defined(TEST_PAUSA) || defined(TEST_PAUSA_SALIR)
        if (testPausa > 1) testPausa--;     /* a 1, la pide hasta que se pueda abrir */
        else if (testPausa) pidePausa = TRUE;
#endif
        /* pausa solo con la partida en juego: ni fundidos, ni muertes, ni el final */
        if (pidePausa && estado == JUGANDO && !mundo.final &&
            !(prota.checks & ((1 << CHECK_CAMBIO) | (1 << CHECK_MUERTE))) &&
            mapaZona(room_numbers[roomActual]) != MAPA_NO_ZONA)
        {
#if defined(TEST_PAUSA) || defined(TEST_PAUSA_SALIR)
            testPausa = 0;
#endif
            if (pausaMenu(room_numbers[roomActual], variante, devMode) == PAUSA_SALIR)
            {
                finPartida = FIN_SALIR;     /* ya en negro y sin sprites */
                continue;
            }
            cuadro();                       /* sprites otra vez, en el mismo vblank en que vuelve la vista */
            padAnt = 0xFFFF;
            startUsado = TRUE;
            continue;
        }

        if (!(pad & BUTTON_START))          /* con START pulsado el juego se para (ver devMode) */
        {
            /* 50 pasos de logica por segundo: en NTSC se salta uno de cada 6 cuadros */
            bool toca = TRUE;
            if (!IS_PAL_SYSTEM && ++ciclo == 6) { ciclo = 0; toca = FALSE; }
            if (toca) logica(opTeclado(&opt, pad));
        }
        if (obj.zonas_liberadas & ~opt.zonas & 7)  /* zona nueva abierta: a la SRAM en cuanto cambia */
        {
            opt.zonas |= obj.zonas_liberadas & 7;
            opGuarda();
        }
        if (prota.vidas != vidasPintadas) marcadorVidas(prota.vidas);
        /* el original no pinta al prota mientras cambia de pantalla ni durante el repintado */
        protaDraw(estado == JUGANDO && !(prota.checks & (1 << CHECK_CAMBIO)));
        malosDraw();
        VDP_updateSprites(1 + NUMERO_MALOS, DMA);
        frameEnd();
    }
    /* fin de la partida: fundido de salida y al titulo */
    spritesOcultos = TRUE;
    if (finPartida == FIN_SIN_VIDAS) palActual = PAL_BLANCO;    /* desde el blanco de la muerte */
    if (finPartida == FIN_SALIR) palActual = PAL_NEGRO;         /* la pausa ya ha hecho el fundido */
    fadeoutBloq();
    soundStop();
    VDP_resetSprites();
    VDP_updateSprites(1, CPU);
    frameEnd();
    return finPartida;
}

int main(bool hardReset)
{
    (void)hardReset;

    msu_drv();

    /* SYS_reset() no pone a cero las estaticas: reiniciar aqui todo el estado */
    palPending = 255;
    pal2Pending = FALSE;
    menusReset();
    opCarga();
#ifdef TEST_IDIOMA_EN
    opt.idioma = IDIOMA_EN;
#endif
#ifdef TEST_MODO_MD
    opMigraPrf1(&opt, 1);
#endif
#ifdef TEST_MODOMD                         /* pruebas: MODO MD (efectos del menu) sin tocar la SRAM */
    opt.modoMD = 1;
#endif
#ifdef TEST_ZONAS                          /* pruebas: zonas liberadas (bits 0-2), sin tocar la SRAM hasta que cambien */
    opt.zonas = TEST_ZONAS & 7;
#endif
#ifdef TEST_VOL                            /* pruebas: volumen de musica y efectos (0-7) */
    opt.volMusica = opt.volFx = TEST_VOL;
#endif
#ifdef TEST_VARIANTE
    variante = TEST_VARIANTE & 3;
    sorteado = TRUE;
#else
    variante = 0;
    sorteado = FALSE;
#endif

    VDP_setScreenWidth256();
    VDP_setWindowHPos(FALSE, 0);
    VDP_clearPlane(WINDOW, TRUE);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setBackgroundColor(0);              /* PAL0[0] = negro (tinta 15 del original, ver export_md_room.py) */
    VDP_resetSprites();
    objPintaTile = objTile;
    objPintaMarcador = objTileMarcador;
    objAnimPuerta = animPuerta;
    objSalaSE = salaSE;
    objBck = bckProta;
    objMuerePuzzle = malosActivaPuzzle13;
    soundInit();
    soundVolume(opt.volMusica, opt.volFx);
    fxaCarga();
#ifdef TEST_SONIDO                          /* ROM de pruebas: arranca en el editor; START sigue al titulo */
    pruebaSonido();
    menuMusicaObliga();
#endif

#ifdef TEST_GAME                            /* modos de prueba de la partida: sin presentacion ni titulo */
    while (TRUE)
    {
#ifdef TEST_SALA                            /* pruebas: empezar en la pantalla TEST_SALA (numero del original) en (TEST_X, TEST_Y) */
        u8 fin = partidaJuega(TEST_SALA, TEST_X, TEST_Y);
#else
        u8 fin = partidaJuega(1, 8, 0);
#endif
        if (fin == FIN_FINAL) { finalShow(FALSE); finalGuarda(); }
        else if (fin == FIN_SIN_VIDAS) outtroShow();
    }
#else
#if !defined(TEST_TITULO) && !defined(TEST_OPCIONES)
    splashShow();
#endif
#ifdef TEST_INTRO                           /* pruebas: la intro como la primera vez, sin tocar la marca */
    introShow(FALSE);
#elif !defined(TEST_TITULO) && !defined(TEST_OPCIONES) && !defined(TEST_AUTO) && !defined(TEST_ONDA)
    if (!introYaVista()) { introShow(FALSE); introGuarda(); }
#endif
#ifdef TEST_OPCIONES
    opcionesMenu();
#endif
    while (TRUE)
    {
        u8 m = tituloMenu();
        if (m == MENU_OPCIONES) { opcionesMenu(); continue; }
        if (m == MENU_INTRO) { introShow(TRUE); continue; }
        if (m == MENU_FINAL) { finalShow(TRUE); continue; }
        if (m == MENU_SONIDO) { pruebaSonido(); menuMusicaObliga(); continue; }
        variante = vtimer & 3;              /* Inicializa_tramas_aleatorias: Pas_Interrupcion & 3 al pulsar empezar */
        sorteado = TRUE;
        u8 sala, x, y;                      /* sin zonas liberadas: PANTALLA_INICIO, BC = #0008 */
        if (!zonaMenu(&sala, &x, &y)) continue;
        u8 fin = partidaJuega(sala, x, y);
        if (fin == FIN_FINAL) { finalShow(FALSE); finalGuarda(); }
        else if (fin == FIN_SIN_VIDAS) outtroShow();
    }
#endif
    return 0;
}
