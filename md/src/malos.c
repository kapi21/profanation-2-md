// Enemigos (SPRITE1-6). Ver malos.h.
#include "malos.h"
#include "malos_data.h"
#include "objetos.h"                    // objAsignaDureza (MAPA_DUREZAS en RAM)
#include "prota.h"                      // mundo.fx

#define DUREZAS_TOTAL       136
#define SND_PLATAFORMA      5
#define IZQUIERDA_MALO      1

Malo malos[NUMERO_MALOS];

void malosCargaSala(u8 n)
{
    for (u8 i = 0; i < NUMERO_MALOS; i++)
    {
        malos[i].id = (u8)(i + 1);
        malos[i].activo = malos[i].visible = 0;
        malos[i].upd = UPD_NADA;
    }
    if (n >= 56) return;
    const MaloDef *d = &malos_def[malos_ini[n]];
    for (u8 i = 0; i < malos_num[n] && i < NUMERO_MALOS; i++, d++)
    {
        Malo *m = &malos[i];            // Coge_Supersprites
        m->y = m->anty = d->y;
        m->x = m->antx = d->x;
        m->idesp = d->idesp;
        m->desp = m->adesp = 0;
        m->icad = m->cad = d->icad;
        m->ancho = d->ancho;
        m->alto = d->alto;
        m->spr = d->spr;
        m->spr_a = 0;
        m->mirada = d->mirada;
        if (m->mirada == IZQUIERDA_MALO)
        {
            m->desp = m->adesp = m->idesp;
            m->x = (u8)(m->x + m->idesp);
        }
        m->checks = d->checks;
        if (m->ancho == 0) continue;    // TIPO_NULO: sin banderas
        switch (d->tipo)
        {
        case MALO_PIEDRA: m->anim = ANIM_PIEDRA; m->upd = UPD_PIEDRA; break;
        default: continue;              // TODO: tipos aún sin portar
        }
        m->activo = 1;                  // Actualiza_Tabla_INT_cfp / _UPD / _isp
        m->visible = 1;
    }
}

// rectangles_collide (IX = prota, IY = enemigo): solape estricto en los dos ejes, con aritmética de 8 bits
static bool solapa(const Malo *m, u8 x, u8 y, u8 ancho, u8 alto)
{
    if (m->x >= (u8)(x + ancho)) return false;
    if (x >= (u8)(m->x + m->ancho)) return false;
    if (m->y >= (u8)(y + alto)) return false;
    if (y >= (u8)(m->y + m->alto)) return false;
    return true;
}

bool malosChoque(u8 pantalla, u8 x, u8 y, u8 ancho, u8 alto)
{
    for (u8 i = 0; i < NUMERO_MALOS; i++)
    {
        Malo *m = &malos[i];
        if (!m->activo || !solapa(m, x, y, ancho, alto)) continue;
        if (m->checks & (1 << CHECK_MATA)) return true;
        if (pantalla != 13) m->checks |= 1 << CHECK_ACTIVAR;    // no_actives_piedras
    }
    return false;
}

// Siguiente_Sprite: SPR_A de 0 a SPR (incluido) y vuelta a 0
static void siguienteSprite(Malo *m)
{
    u8 a = (u8)(m->spr_a + 1);
    m->spr_a = (a > m->spr) ? 0 : a;
}

// Update_Piedra: quieta, cada vez pone pared en las dos columnas de debajo (línea Y+1, X*4 y (X+4)*4). Al activarla
// (Abu la ha tocado), DSPR_PIEDRA_FIN con 26 pasos y Update_Piedra_Cayendo.
static void updatePiedra(Malo *m)
{
    if (m->checks & (1 << CHECK_ACTIVAR))
    {
        mundo.fx = SND_PLATAFORMA;
        m->anim = ANIM_PIEDRA_FIN;
        m->spr = 25;
        m->upd = UPD_PIEDRA_CAYENDO;
        return;
    }
    objAsignaDureza((u8)(m->y + 1), (u8)(m->x * 4), DUREZAS_TOTAL - 1, 0);
    objAsignaDureza((u8)(m->y + 1), (u8)((m->x + 4) * 4), DUREZAS_TOTAL - 1, 0);
}

// Update_Piedra_Cayendo: para del todo al bajar 16 líneas y desaparece (comprobado por Jaime en el original).
// Cada ICAD+1 llamadas, siguiente fotograma; desde el 9, baja 2 líneas; al bajar 4 quita la pared (línea Y-3).
static void updatePiedraCayendo(Malo *m)
{
    if (m->desp == 16) return;
    if (m->cad) { m->cad--; return; }
    m->cad = m->icad;
    siguienteSprite(m);
    if (m->spr_a < 9) return;
    m->y = (u8)(m->y + 2);
    m->desp = (u8)(m->desp + 2);
    if (m->desp == 16) m->visible = 0;      // visto en el original (Jaime, 6-dic): al acabar de caer desaparece
    if (m->desp != 4) return;
    objAsignaDureza((u8)(m->y - 3), (u8)(m->x * 4), 0xFF, 0);        // quito_durezas_piedra_UPC
    objAsignaDureza((u8)(m->y - 3), (u8)((m->x + 4) * 4), 0xFF, 0);
}

void malosUpdateUno(Malo *m)
{
    switch (m->upd)
    {
    case UPD_PIEDRA: updatePiedra(m); break;
    case UPD_PIEDRA_CAYENDO: updatePiedraCayendo(m); break;
    default: break;
    }
}

void malosUpdate(u8 pas_interrupcion)
{
    u8 i0 = (pas_interrupcion & 1) ? 0 : 3;
    for (u8 i = i0; i < i0 + 3; i++)
    {
        Malo *m = &malos[i];
        if (!m->activo) continue;
        malosUpdateUno(m);
        m->antx = m->x;
        m->anty = m->y;
        m->adesp = m->desp;
    }
}

u8 maloFrame(const Malo *m)
{
    if (m->anim == ANIM_PIEDRA_FIN) return dspr_piedra_fin[m->spr_a < 26 ? m->spr_a : 25];
    return dspr_piedra[0];
}

// muere_por_puzzle (pieza mala del puzle 13): SPRITE2, SPRITE3 y SPRITE5 reciben CHECK_ACTIVAR
void malosActivaPuzzle13(void)
{
    malos[1].checks |= 1 << CHECK_ACTIVAR;
    malos[2].checks |= 1 << CHECK_ACTIVAR;
    malos[4].checks |= 1 << CHECK_ACTIVAR;
}
