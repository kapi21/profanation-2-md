// Pruebas y editor de los efectos (build.bat "EXTRA_FLAGS=-DTEST_SONIDO"). Arriba/abajo elige fila, izquierda/derecha
// cambia, A o C suena el efecto (en RESTABLECER y GUARDAR, la accion) y B calla.
#ifdef TEST_SONIDO
#include <genesis.h>
#include "sound.h"

enum { F_EFECTO, F_TONO, F_DURACION, F_VOLUMEN, F_RUIDO, F_TIMBRE, F_RESTABLECER, F_GUARDAR, F_MUSICA, N_FILAS };

static const char *const ETIQUETA[N_FILAS] = {
    "EFECTO", "TONO", "DURACION", "VOLUMEN", "RUIDO", "TIMBRE", "RESTABLECER", "GUARDAR", "MUSICA",
};
static const u8 FILA_Y[N_FILAS] = { 4, 7, 9, 11, 13, 15, 18, 20, 23 };
static const char *const EFECTO[FXA_NUM] = {
    "1 SALTO", "2 MUERTE", "3 GOTA", "4 ABRIR PUERTA", "5 PIEDRA", "6 COGER", "7 SELECCION", "8 SUELO",
};
static const char *const MUSICA[3] = { "NO", "MENU", "PARTIDA" };

static u8 fx, musica;

static void valor(u8 fila, const char *t)
{
    VDP_clearText(16, FILA_Y[fila], 16);
    VDP_drawText(t, 16, FILA_Y[fila]);
}

static void pinta(u8 sel)
{
    const FxAjuste *a = &fxAjustes[fx];
    char t[20];
    for (u8 i = 0; i < N_FILAS; i++)
    {
        VDP_drawText(i == sel ? ">" : " ", 1, FILA_Y[i]);
        VDP_drawText(ETIQUETA[i], 3, FILA_Y[i]);
    }
    valor(F_EFECTO, EFECTO[fx]);
    sprintf(t, "%s%d", a->tono > 0 ? "+" : "", a->tono);
    valor(F_TONO, t);
    sprintf(t, "%d%%", a->dur);
    valor(F_DURACION, t);
    sprintf(t, "%d", a->vol);
    valor(F_VOLUMEN, t);
    valor(F_RUIDO, a->ruido ? "SI" : "NO");
    if (a->timbre == FXA_PSG) valor(F_TIMBRE, "--");
    else { sprintf(t, "%d", a->timbre); valor(F_TIMBRE, t); }
    valor(F_MUSICA, MUSICA[musica]);
}

// izquierda/derecha en la fila sel; d = -1 o +1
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
        break;
    }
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
    u16 antes = 0xFFFF;
    bool repinta = TRUE;
    fx = 0; musica = 0;                          // SYS_reset no pone a cero las estaticas
    PAL_setColor(0, 0x000);
    PAL_setColor(15, 0xEEE);
    VDP_drawText("EDITOR DE EFECTOS", 7, 1);
    VDP_drawText("A/C SONAR  B CALLAR", 6, 26);
    while (TRUE)
    {
        u16 j = JOY_readJoypad(JOY_1), p = j & ~antes;
        antes = j;
        if (p & BUTTON_UP)   { sel = sel ? sel - 1 : N_FILAS - 1; repinta = TRUE; }
        if (p & BUTTON_DOWN) { sel = sel + 1 < N_FILAS ? sel + 1 : 0; repinta = TRUE; }
        if (p & (BUTTON_LEFT | BUTTON_RIGHT)) { cambia(sel, (p & BUTTON_RIGHT) ? 1 : -1); repinta = TRUE; }
        if (p & (BUTTON_A | BUTTON_C))
        {
            if (sel == F_RESTABLECER) { fxaDefecto(&fxAjustes[fx], fx, fxPatch[fx]); repinta = TRUE; }
            if (sel == F_GUARDAR)
            {
                fxaGuarda();
                VDP_drawText("GUARDADO", 16, FILA_Y[F_GUARDAR]);
            }
            else fxPlay(fx + 1);
        }
        if (p & BUTTON_B) { soundStop(); musica = 0; repinta = TRUE; }
        if (repinta)
        {
            VDP_clearText(16, FILA_Y[F_GUARDAR], 16);
            pinta(sel);
            repinta = FALSE;
        }
        SYS_doVBlankProcess();
    }
}
#endif
