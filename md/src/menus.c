#include <genesis.h>
#include "menus.h"
#include "codigo.h"
#include "vram.h"
#include "test.h"
#include "textos.h"
#include "splash_data.h"
#include "menu_data.h"
#include "malos.h"
#include "sound.h"
#include "prota.h"
#include "abu_data.h"
#include "menufx.h"

/* ---------------------------------------------------------------- ritmo y paletas */

/* Color de MD 0BGR (niveles 0-7 por canal en los bits 1-3, 5-7 y 9-11) -> mezcla 75% propio, 25% gris */
static u16 suaviza(u16 c)
{
    u16 r = (c >> 1) & 7, g = (c >> 5) & 7, b = (c >> 9) & 7;
    u16 l = (r * 3 + g * 6 + b + 5) / 10;
    r = (r * 3 + l + 2) / 4;
    g = (g * 3 + l + 2) / 4;
    b = (b * 3 + l + 2) / 4;
    return (b << 9) | (g << 5) | (r << 1);
}

void palEstilo(u16 *dst, const u16 *src)    /* opcion colores: suavizada o CPC tal cual */
{
    for (u16 i = 0; i < 16; i++) dst[i] = opt.colores ? suaviza(src[i]) : src[i];
}

static u16 palDestino[64];                  /* las 4 paletas del menu a brillo 8 */
static u8 brillo;                           /* 0 (negro) - 8 */
static bool palSucia;
static u8 ciclo;
void (*menuFadeFx)(s8 k) = NULL;

static void palEscribe(void)                /* a la cola de DMA: se escribe en el vblank (CRAM sin puntos) */
{
    static u16 t[64];                       /* static: la DMA se hace despues */
    for (u8 i = 0; i < 64; i++)
    {
        u16 c = palDestino[i];
        u16 r = ((c >> 1) & 7) * brillo / 8, g = ((c >> 5) & 7) * brillo / 8, b = ((c >> 9) & 7) * brillo / 8;
        t[i] = (b << 9) | (g << 5) | (r << 1);
    }
    PAL_setColors(0, t, 64, DMA_QUEUE);
    palSucia = FALSE;
}

bool menuFrame(void)
{
    if (palSucia) palEscribe();
    SYS_doVBlankProcess();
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

void menuEsperaSuelta(void)                 /* sin bloquear: lo que este pulsado no cuenta hasta soltarlo y volver a pulsar */
{
    padAnt = 0xFFFF;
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

u16 textoTileBase = FUENTE_TILE;

void textoPinta(VDPPlane plano, u8 col, u8 fila, const char *s, u16 pal)
{
    u16 row[32];
    u8 n = 0;
    for (; s[n] && n < 32 && col + n < 64; n++)    /* 32-63: la pantalla de pausa (pausa.c) */
    {
        u16 t = textoTile(s[n]);
        if (t == TEXTO_NO_HAY) t = textoTile(' ');
        row[n] = TILE_ATTR_FULL(pal, TRUE, FALSE, FALSE, textoTileBase + t);
    }
    if (n) VDP_setTileMapDataRow(plano, row, fila, col, n, CPU);
}

u8 textoCentro(const char *s)
{
    u8 n = strlen(s);
    return n >= 32 ? 0 : (32 - n) / 2;
}

/* ---------------------------------------------------------------- presentacion */

/* Como en OPA (intro.c): tres pantallas con fundido (8 pasos de 3), ~3 s cada una: KAP «presenta», «un juego de» 4MHz y la
   pantalla de carga del disco original (con el «MD» sobre el logo). La imagen (splash_data, PAL0) va en el plano B y el texto
   con la tipografia del juego (PAL2, tintas del marcador) en el plano A. La de carga es de 40 columnas (pixeles de modo 0 a
   doble de ancho, como en el CPC) y no lleva texto: la MD pasa a H40 solo mientras se ve. */
void splashShow(void)
{
    bool todas = FALSE;
    menuFadeFx = NULL;
    menuEsperaSuelta();
    VDP_loadTileData(fuente_tiles, FUENTE_TILE, FUENTE_TILE_COUNT, CPU);
    menuPalSet(PAL2, marcador_palette);
    for (u8 n = 0; n < NUM_SPLASH && !todas; n++)
    {
        const SplashDef *s = &splashes[n];
        menuNegro();
        menuFrame();
        menuLimpia();
        if (s->ancho == 40) VDP_setScreenWidth320(); else VDP_setScreenWidth256();      /* con la pantalla en negro */
        VDP_loadTileData(s->tiles, MENU_TILE, s->ntiles, CPU);
        VDP_setTileMapDataRectEx(BG_B, s->map, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, MENU_TILE), 0, 0, s->ancho, 28, s->ancho, CPU);
        if (s->filaTexto != SPLASH_SIN_TEXTO)
        {
            const char *t = texto(n == 0 ? TX_PRESENTA : TX_UN_JUEGO_DE);
            textoPinta(BG_A, textoCentro(t), s->filaTexto, t, PAL2);
        }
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
    VDP_setScreenWidth256();                        /* de vuelta a H32 (ya en negro) */
    menuLimpia();
    menuEsperaSuelta();
}

/* ---------------------------------------------------------------- titulo */

/* inicio_menu_sm: la sala 0 (menu_data: con el logo que pone Vuelca_Marcador), el marcador en negro (TINTAS_NEGRO: en
   la MD, sin marcador), las dos gotas sin sonido y los creditos (Texto_Marcador) con Scroll_Texto en la fila 1 de la zona
   de juego (BC = #0800, 31 caracteres desde la columna 0). En vez de las teclas 1-3, una lista con cursor en las filas
   del original (Y = #58, #68, #78; X = #58): JUGAR / OPCIONES / VER INTRO. */
#define TIT_FILA0       (ROOM_Y + 0x58 / 8)
#define TIT_COL         (0x58 / 8)
#define TIT_CURSOR      (TIT_COL - 2)
#define CREDITOS_FILA   (ROOM_Y + 1)
#define CREDITOS_ANCHO  31
#define CREDITOS_CUADROS 7                  /* pasos por caracter (medido en el emulador del original: 6-7) */
#define SND_SELECCION   7
#define SND_DEV_SI      6                   /* SND_COGER: modo desarrollo activado */
#define SND_DEV_NO      8                   /* el del suelo: desactivado */

static u8 titItems[4];
static u8 titNum;

static void titArma(void)
{
    titNum = 0;
    titItems[titNum++] = TX_JUGAR;
    titItems[titNum++] = TX_OPCIONES;
    titItems[titNum++] = TX_VER_INTRO;
    if (finalDesbloqueado()) titItems[titNum++] = TX_VER_FINAL;
}

static char creditos[CREDITOS_ANCHO + 1];   /* Buffer_Scroll */
static u16 credPos;                         /* siguiente caracter del texto; mas alla del final, espacios */
static u8 credCuenta;
static u8 menuPas;                          /* Pas_Interrupcion para los enemigos */

static void creditosIni(void)
{
    memset(creditos, ' ', CREDITOS_ANCHO);
    creditos[CREDITOS_ANCHO] = 0;
    credPos = 0;
    credCuenta = 0;
}

/* Scroll_Texto: el buffer corre a la izquierda y entra el siguiente caracter; al acabar el texto entran espacios hasta
   que sale entero, y vuelta a empezar (inicio_bucle_menu lo llama otra vez) */
static void creditosPaso(u8 tx)
{
    if (credCuenta) { credCuenta--; return; }
    credCuenta = CREDITOS_CUADROS - 1;
    const char *t = texto(tx);
    u16 n = strlen(t);
    textoDesplaza(creditos, CREDITOS_ANCHO, t, credPos);
    if (++credPos >= n + CREDITOS_ANCHO) credPos = 0;
    textoPinta(BG_A, 0, CREDITOS_FILA, creditos, PAL2);
}

/* Fondo del titulo (tambien el de las opciones y el de elegir zona): sala 0, paletas y las gotas */
static void tituloFondo(void)
{
    u16 p[16];
    menuNegro();
    menuFrame();
    menuLimpia();
    VDP_loadTileData(menu_tiles, MENU_TILE, MENU_TILE_COUNT, CPU);
    VDP_loadTileData(malos_tiles, MALO_TILE, MALOS_TILE_COUNT, CPU);
    VDP_loadTileData(fuente_tiles, FUENTE_TILE, FUENTE_TILE_COUNT, CPU);
    VDP_setTileMapDataRectEx(BG_B, menu_map, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, MENU_TILE), 0, ROOM_Y, 32, 16, 32, CPU);
    palEstilo(p, menu_palette); menuPalSet(PAL0, p);
    palEstilo(p, pal_sprites[PAL_JUEGO]); menuPalSet(PAL1, p);
    palEstilo(p, marcador_palette); menuPalSet(PAL2, p);
    malosCargaSala(0);                      /* Coge_Supersprites de PANTALLA_MENU */
    menuPas = 0;
    creditosIni();
    menuFadeFx = opt.modoMD ? waveFx : NULL;    /* MODO MD: fundidos ondulando y brillo en el logo */
    shineStart();
}

static void tituloSale(void)                /* fundido de salida de las pantallas con el fondo del titulo */
{
    shineStop();
    menuFadeOut();
    menuFadeFx = NULL;
    VDP_resetSprites();
    VDP_updateSprites(1, CPU);
}

/* Un paso del fondo: enemigos y creditos; los sprites, en cada cuadro */
static void tituloCuadro(u8 tx)
{
    bool paso = menuFrame();
    if (paso)
    {
        malosUpdate(menuPas++);
        creditosPaso(tx);
        shineTick();
    }
    VDP_setSpriteFull(0, -32, -32, SPRITE_SIZE(1, 1), 0, 1);   /* sin Abu: el sprite 0 solo enlaza con los enemigos */
    malosDraw();
    u8 n = shineSprites(1 + NUMERO_MALOS);  /* la franja del brillo, detras de las gotas */
    if (n) VDP_setSpriteLink(NUMERO_MALOS, NUMERO_MALOS + 1);
    VDP_updateSprites(1 + NUMERO_MALOS + n, DMA);
}

static void tituloLista(u8 sel)
{
    for (u8 i = 0; i < titNum; i++)
    {
        textoPinta(BG_A, TIT_CURSOR, TIT_FILA0 + i * 2, i == sel ? "-" : " ", PAL2);
        textoPinta(BG_A, TIT_COL, TIT_FILA0 + i * 2, texto(titItems[i]), PAL2);
    }
}

static u8 tituloSel;
static bool menuSonando;                    /* la musica del menu ya suena (de titulo a opciones no vuelve a empezar) */
bool devDesbloqueado;                       /* modo desarrollo desbloqueado con el codigo del titulo (no se guarda: dura hasta apagar) */

void menusReset(void)                       /* SYS_reset no pone a cero las estaticas */
{
    devDesbloqueado = FALSE;
    tituloSel = 0;
    menuSonando = FALSE;
    brillo = 0;
    palSucia = FALSE;
    menuFadeFx = NULL;
    menuFxReset();
}

void menuMusica(void)
{
    if (!menuSonando) { songPlay(&song_menu); menuSonando = TRUE; }
    soundVolume(opt.volMusica, opt.volFx);
}

void menuMusicaObliga(void)
{
    menuSonando = FALSE;
    menuMusica();
}

u8 tituloMenu(void)
{
    titArma();
    if (tituloSel >= titNum) tituloSel = 0;
    tituloFondo();
    menuMusica();
    tituloLista(tituloSel);
    menuFadeIn();
#ifdef TEST_ONDA
    for (u8 k = 0;; k = (k + 1) & 15) { menuPaso(); waveFx(k < 8 ? k : 15 - k); }
#endif
    menuEsperaSuelta();
    Codigo codigo, codigoDev;
    codigoIni(&codigo);
    codigoIni(&codigoDev);
    while (TRUE)
    {
        tituloCuadro(TX_CREDITOS);
        u16 e = menuPulsado();
        if (!e) continue;
        /* Un boton por flanco hacia el codigo (prioridad al esperado; si no, el bit mas bajo) */
        u16 b = 0;
        for (u16 m = 1; m; m <<= 1)
            if (e & m) { b = m; break; }
        u8 cr = codigoPaso(&codigo, b);
        u8 crDev = codigoDevPaso(&codigoDev, b);
        if (cr == CODIGO_OK)
        {
            for (u8 f = 0; f < 4; f++) tituloCuadro(TX_CREDITOS);
            tituloSale();
            return MENU_SONIDO;
        }
        if (crDev == CODIGO_OK)             /* modo desarrollo: se alterna; suena el efecto de coger (si se activa) o el del suelo */
        {
            devDesbloqueado = !devDesbloqueado;
            fxPlay(devDesbloqueado ? SND_DEV_SI : SND_DEV_NO);
            continue;
        }
        if (crDev == CODIGO_AVANCE && cr != CODIGO_AVANCE) cr = CODIGO_AVANCE;     /* el codigo en marcha tampoco confirma el menu */
        u8 ant = tituloSel;
        if (e & BUTTON_UP) tituloSel = tituloSel ? tituloSel - 1 : (u8)(titNum - 1);
        if (e & BUTTON_DOWN) tituloSel = (tituloSel + 1) % titNum;
        if (ant != tituloSel)
        {
            textoPinta(BG_A, TIT_CURSOR, TIT_FILA0 + ant * 2, " ", PAL2);
            textoPinta(BG_A, TIT_CURSOR, TIT_FILA0 + tituloSel * 2, "-", PAL2);
            fxPlay(SND_SELECCION);
        }
        if (cr == CODIGO_AVANCE) continue;      /* mientras avanza el codigo, B/A no confirman el menu */
        if (e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) break;
    }
    fxPlay(SND_SELECCION);
    u8 tx = titItems[tituloSel];
    u8 r = tx == TX_JUGAR ? MENU_JUGAR : tx == TX_OPCIONES ? MENU_OPCIONES
         : tx == TX_VER_FINAL ? MENU_FINAL : MENU_INTRO;
    for (u8 f = 0; f < 4; f++) tituloCuadro(TX_CREDITOS);
    tituloSale();
    return r;
}

/* ---------------------------------------------------------------- opciones */

/* Mismo fondo que el titulo. El titulo de la pantalla en la fila de JUGAR y la lista debajo de la zona de juego (donde
   en el juego va el marcador; en el menu esta en negro): etiqueta en OP_COL, valor en OP_VAL. Arriba/abajo mueve,
   izquierda/derecha (y A) cambia el valor, B o VOLVER sale y guarda. Solo se redibujan las lineas que cambian. */
enum { OP_IDIOMA, OP_MUSICA, OP_EFECTOS, OP_BOTONES, OP_CRUCETA, OP_COLORES, OP_MODOMD, OP_VOLVER, OP_NUM };
static const u8 OP_TX[OP_NUM] = {TX_IDIOMA, TX_MUSICA, TX_EFECTOS, TX_BOTONES, TX_CRUCETA, TX_COLORES, TX_MODO_MD, TX_VOLVER};
#define OP_FILA0    MARC_Y
#define OP_CURSOR   0
#define OP_COL      2
#define OP_VAL      16
#define OP_VAL_ANCHO 15

static void opValor(u8 i)
{
    char v[OP_VAL_ANCHO + 1];
    const char *t = "";
    char num[2] = {0, 0};
    switch (i)
    {
    case OP_IDIOMA: t = texto(opt.idioma == IDIOMA_EN ? TX_INGLES : TX_ESPANOL); break;
    case OP_MUSICA: num[0] = '0' + opt.volMusica; t = num; break;
    case OP_EFECTOS: num[0] = '0' + opt.volFx; t = num; break;
    case OP_BOTONES: t = texto(opt.botones ? TX_A_LARGO : TX_A_CORTO); break;
    case OP_CRUCETA: t = texto(opt.cruceta ? TX_SI : TX_NO); break;
    case OP_COLORES: t = texto(opt.colores ? TX_SUAVES : TX_CPC); break;
    case OP_MODOMD: t = texto(opt.modoMD ? TX_SI : TX_NO); break;
    default: break;
    }
    u8 k = 0;
    for (; t[k] && k < OP_VAL_ANCHO; k++) v[k] = t[k];
    for (; k < OP_VAL_ANCHO; k++) v[k] = ' ';
    v[OP_VAL_ANCHO] = 0;
    textoPinta(BG_A, OP_VAL, OP_FILA0 + i, v, PAL2);
}

static void opLinea(u8 i, u8 sel)
{
    textoPinta(BG_A, OP_CURSOR, OP_FILA0 + i, i == sel ? "-" : " ", PAL2);
    textoPinta(BG_A, OP_COL, OP_FILA0 + i, texto(OP_TX[i]), PAL2);
    opValor(i);
}

static void opTodo(u8 sel)                  /* al entrar y al cambiar de idioma */
{
    VDP_clearTileMapRect(BG_A, 0, TIT_FILA0, 32, 1);
    textoPinta(BG_A, textoCentro(texto(TX_OPCIONES)), TIT_FILA0, texto(TX_OPCIONES), PAL2);
    VDP_clearTileMapRect(BG_A, 0, OP_FILA0, 32, OP_NUM);
    for (u8 i = 0; i < OP_NUM; i++) opLinea(i, sel);
}

static void opPaletas(void)                 /* la opcion de colores, al momento */
{
    u16 p[16];
    palEstilo(p, menu_palette); menuPalSet(PAL0, p);
    palEstilo(p, pal_sprites[PAL_JUEGO]); menuPalSet(PAL1, p);
    palEstilo(p, marcador_palette); menuPalSet(PAL2, p);
}

/* d = -1 / +1 (izquierda / derecha): se para en 0 y 7; d = 2 (A o C): sube y de 7 pasa a 0 */
static u8 volPaso(u8 v, s8 d)
{
    if (d == 2) return (v + 1) & 7;
    if (d < 0) return v ? v - 1 : 0;
    return v < 7 ? v + 1 : 7;
}

static void opCambia(u8 i, s8 d)
{
    switch (i)
    {
    case OP_IDIOMA: opt.idioma = (opt.idioma + 1) % IDIOMA_NUM; break;
    case OP_MUSICA: opt.volMusica = volPaso(opt.volMusica, d); soundVolume(opt.volMusica, opt.volFx); break;
    case OP_EFECTOS: opt.volFx = volPaso(opt.volFx, d); soundVolume(opt.volMusica, opt.volFx); fxPlay(SND_SELECCION); break;
    case OP_BOTONES: opt.botones ^= 1; break;
    case OP_CRUCETA: opt.cruceta ^= 1; break;
    case OP_COLORES: opt.colores ^= 1; opPaletas(); break;
    case OP_MODOMD:                         /* al momento: brillo y, al salir, la ondulacion */
        opt.modoMD ^= 1;
        menuFadeFx = opt.modoMD ? waveFx : NULL;
        if (opt.modoMD) shineStart(); else shineStop();
        break;
    default: break;
    }
}

void opcionesMenu(void)
{
    u8 sel = 0;
    tituloFondo();
    opTodo(sel);
    menuFadeIn();
    menuEsperaSuelta();
    while (TRUE)
    {
        tituloCuadro(TX_CREDITOS);
        u16 e = menuPulsado();
        u8 ant = sel;
        if (e & BUTTON_UP) sel = sel ? sel - 1 : OP_NUM - 1;
        if (e & BUTTON_DOWN) sel = (sel + 1) % OP_NUM;
        if (ant != sel)
        {
            textoPinta(BG_A, OP_CURSOR, OP_FILA0 + ant, " ", PAL2);
            textoPinta(BG_A, OP_CURSOR, OP_FILA0 + sel, "-", PAL2);
            if (sel != OP_EFECTOS) fxPlay(SND_SELECCION);
        }
        if (e & BUTTON_B) break;
        if (sel == OP_VOLVER && (e & (BUTTON_A | BUTTON_C | BUTTON_START))) break;
        s8 d = (e & BUTTON_LEFT) ? -1 : (e & BUTTON_RIGHT) ? 1 : (e & (BUTTON_A | BUTTON_C)) ? 2 : 0;
        if (d && sel != OP_VOLVER)
        {
            opCambia(sel, d);
            if (sel == OP_IDIOMA) { opTodo(sel); creditosIni(); }
            else opValor(sel);
        }
    }
    opGuarda();
    fxPlay(SND_SELECCION);
    for (u8 f = 0; f < 4; f++) tituloCuadro(TX_CREDITOS);
    tituloSale();
}

/* ---------------------------------------------------------------- elegir zona */

/* nuevo_menu: si hay zonas liberadas, TEMPLO y SELVA arriba (#5830, #5890 = Y, X) y HIELO y FUEGO debajo (#6830,
   #6890) si estan abiertas, con Texto_NuevoMenu en los creditos. Salidas de fase_1..fase_4 (sala, BC = Y,X). En vez de
   las teclas 1-4, el mismo cursor que el titulo; B vuelve (ESC en el original). */
static const u8 ZONA_TX[4] = {TX_TEMPLO, TX_SELVA, TX_HIELO, TX_FUEGO};
static const u8 ZONA_FILA[4] = {ROOM_Y + 0x58 / 8, ROOM_Y + 0x58 / 8, ROOM_Y + 0x68 / 8, ROOM_Y + 0x68 / 8};
static const u8 ZONA_COL[4] = {0x30 / 8, 0x90 / 8, 0x30 / 8, 0x90 / 8};
static const u8 ZONA_SALA[4] = {1, 14, 32, 46};
static const u8 ZONA_X[4] = {0x08, 0x3A, 0x04, 0x1C};
static const u8 ZONA_Y[4] = {0x00, 0x08, 0x58, 0x58};

static void zonaCursor(u8 z, bool si)
{
    textoPinta(BG_A, ZONA_COL[z] - 2, ZONA_FILA[z], si ? "-" : " ", PAL2);
}

bool zonaMenu(u8 *sala, u8 *x, u8 *y)
{
    u8 lista[4];
    u8 n = zonasOfrecidas(opt.zonas, lista);
    if (n == 0) { *sala = ZONA_SALA[0]; *x = ZONA_X[0]; *y = ZONA_Y[0]; menuSonando = FALSE; return TRUE; }
    tituloFondo();
    for (u8 i = 0; i < n; i++) textoPinta(BG_A, ZONA_COL[lista[i]], ZONA_FILA[lista[i]], texto(ZONA_TX[lista[i]]), PAL2);
    u8 sel = 0;
    zonaCursor(lista[sel], TRUE);
    menuFadeIn();
    menuEsperaSuelta();
    bool ok = FALSE;
    while (TRUE)
    {
        tituloCuadro(TX_ELIGE_ZONA);
        u16 e = menuPulsado();
        u8 ant = sel;
        if (e & (BUTTON_UP | BUTTON_LEFT)) sel = sel ? sel - 1 : n - 1;
        if (e & (BUTTON_DOWN | BUTTON_RIGHT)) sel = (sel + 1) % n;
        if (ant != sel) { zonaCursor(lista[ant], FALSE); zonaCursor(lista[sel], TRUE); fxPlay(SND_SELECCION); }
        if (e & BUTTON_B) break;
        if (e & (BUTTON_A | BUTTON_C | BUTTON_START)) { ok = TRUE; break; }
    }
    fxPlay(SND_SELECCION);
    for (u8 f = 0; f < 4; f++) tituloCuadro(TX_ELIGE_ZONA);
    tituloSale();
    u8 z = lista[sel];
    *sala = ZONA_SALA[z]; *x = ZONA_X[z]; *y = ZONA_Y[z];
    if (ok) menuSonando = FALSE;            /* a la partida: su musica */
    return ok;
}
