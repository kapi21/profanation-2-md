// Editor de efectos de sonido (easter egg desde el titulo; tambien -DTEST_SONIDO). Tipografia del juego (sin % ni +
// en las cadenas: la fuente no los tiene). START vuelve. A/C suena, B calla, GUARDAR escribe en SRAM.
#include <genesis.h>
#include "menus.h"
#include "sound.h"
#include "textos.h"
#include "vram.h"
#include "marcador_data.h"
#include "menufx.h"

enum { F_EFECTO, F_TONO, F_DURACION, F_VOLUMEN, F_RUIDO, F_TIMBRE, F_RESTABLECER, F_GUARDAR, F_MUSICA, N_FILAS };

static const char *const ETIQUETA[N_FILAS] = {
    "efecto", "tono", "duracion", "volumen", "ruido", "timbre", "restablecer", "guardar", "musica",
};
static const u8 FILA_Y[N_FILAS] = { 4, 7, 9, 11, 13, 15, 18, 20, 23 };
/* sin caracteres que falten en fuente_char (no hay % ni +) */
static const char *const EFECTO[FXA_NUM] = {
    "1 salto", "2 muerte", "3 gota", "4 abrir", "5 piedra", "6 coger", "7 seleccion", "8 suelo",
};
static const char *const MUSICA[3] = { "no", "menu", "partida" };

static u8 fx, musica;

static void escribeNum(char *t, s16 n)
{
    char *p = t;
    if (n < 0) { *p++ = '-'; n = -n; }
    if (n >= 100) { *p++ = '0' + n / 100; n %= 100; *p++ = '0' + n / 10; *p++ = '0' + n % 10; }
    else if (n >= 10) { *p++ = '0' + n / 10; *p++ = '0' + n % 10; }
    else *p++ = '0' + n;
    *p = 0;
}

static void valor(u8 fila, const char *t)
{
    textoPinta(BG_A, 16, FILA_Y[fila], "                ", PAL2);
    textoPinta(BG_A, 16, FILA_Y[fila], t, PAL2);
}

static void pinta(u8 sel)
{
    const FxAjuste *a = &fxAjustes[fx];
    char t[20];
    for (u8 i = 0; i < N_FILAS; i++)
    {
        textoPinta(BG_A, 1, FILA_Y[i], i == sel ? "-" : " ", PAL2);
        textoPinta(BG_A, 3, FILA_Y[i], ETIQUETA[i], PAL2);
    }
    valor(F_EFECTO, EFECTO[fx]);
    escribeNum(t, a->tono);
    valor(F_TONO, t);
    escribeNum(t, a->dur);                  /* sin %: tipografia no lo tiene */
    valor(F_DURACION, t);
    escribeNum(t, a->vol);
    valor(F_VOLUMEN, t);
    valor(F_RUIDO, a->ruido ? "si" : "no");
    if (a->timbre == FXA_PSG) valor(F_TIMBRE, "--");
    else { escribeNum(t, a->timbre); valor(F_TIMBRE, t); }
    valor(F_MUSICA, MUSICA[musica]);
}

static void cambia(u8 sel, s8 d)
{
    FxAjuste *a = &fxAjustes[fx];
    switch (sel)
    {
    case F_EFECTO:   fx = (fx + FXA_NUM + d) % FXA_NUM; break;
    case F_TONO:     if (a->tono + d >= -FXA_TONO_MAX && a->tono + d <= FXA_TONO_MAX) a->tono += d; break;
    case F_DURACION:
    {
        s16 n = a->dur + d * FXA_DUR_PASO;
        if (n >= FXA_DUR_MIN && n <= FXA_DUR_MAX) a->dur = n;
    }
        break;
    case F_VOLUMEN:  if (a->vol + d >= 0 && a->vol + d <= 7) a->vol += d; break;
    case F_RUIDO:    a->ruido = !a->ruido; break;
    case F_TIMBRE:   if (a->timbre != FXA_PSG) a->timbre = (a->timbre + FXA_TIMBRES + d) % FXA_TIMBRES; break;
    case F_MUSICA:
        musica = (musica + 3 + d) % 3;
        if (musica == 0) soundStop();
        else songPlay(musica == 1 ? &song_menu : &song_ingame);
        break;
    default: break;
    }
}

void pruebaSonido(void)
{
    u8 sel = F_EFECTO;
    bool repinta = TRUE;
    u16 p[16];
    fx = 0;
    musica = 0;

    menuFadeFx = NULL;
    menuNegro();
    menuFrame();
    menuLimpia();
    VDP_loadTileData(fuente_tiles, FUENTE_TILE, FUENTE_TILE_COUNT, CPU);
    textoTileBase = FUENTE_TILE;
    for (u8 i = 0; i < 16; i++) p[i] = 0;
    menuPalSet(PAL0, p);
    menuPalSet(PAL1, p);
    palEstilo(p, marcador_palette);
    menuPalSet(PAL2, p);
    textoPinta(BG_A, textoCentro("editor de efectos"), 1, "editor de efectos", PAL2);
    textoPinta(BG_A, textoCentro("a-c sonar  b callar  start salir"), 26,
               "a-c sonar  b callar  start salir", PAL2);
    menuFadeIn();
    menuEsperaSuelta();

    while (TRUE)
    {
        menuFrame();
        u16 e = menuPulsado();
        if (e & BUTTON_START) break;
        if (e & BUTTON_UP)   { sel = sel ? sel - 1 : N_FILAS - 1; repinta = TRUE; }
        if (e & BUTTON_DOWN) { sel = sel + 1 < N_FILAS ? sel + 1 : 0; repinta = TRUE; }
        if (e & (BUTTON_LEFT | BUTTON_RIGHT)) { cambia(sel, (e & BUTTON_RIGHT) ? 1 : -1); repinta = TRUE; }
        if (e & (BUTTON_A | BUTTON_C))
        {
            if (sel == F_RESTABLECER) { fxaDefecto(&fxAjustes[fx], fx, fxPatch[fx]); repinta = TRUE; }
            if (sel == F_GUARDAR)
            {
                fxaGuarda();
                valor(F_GUARDAR, "guardado");
            }
            else fxPlay(fx + 1);
        }
        if (e & BUTTON_B) { soundStop(); musica = 0; repinta = TRUE; }
        if (repinta)
        {
            valor(F_GUARDAR, "");
            pinta(sel);
            repinta = FALSE;
        }
    }
    menuFadeOut();
    menuLimpia();
    soundStop();
    textoTileBase = FUENTE_TILE;
}
