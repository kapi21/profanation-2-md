// Enemigos (SPRITE1-6). Ver malos.h.
#include "malos.h"
#include "malos_data.h"
#include "objetos.h"                    // objAsignaDureza (MAPA_DUREZAS en RAM)
#include "prota.h"                      // mundo.fx

#define DUREZAS_TOTAL       136
#define SND_PLATAFORMA      5
#define SND_GOTA            3

Malo malos[NUMERO_MALOS];
static u8 salaMalos;                    // PANTALLA_ACTUAL: en la del menu (0) la gota no suena

void malosCargaSala(u8 n)
{
    salaMalos = n;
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
        if (m->ancho == 0 || d->upd == UPD_NADA) continue;    // TIPO_NULO o tipo aún sin portar: sin banderas
        m->anim = d->anim;
        m->upd = d->upd;
        m->activo = 1;                  // Actualiza_Tabla_INT_cfp / _UPD / _isp
        m->visible = d->upd != UPD_PINCHOS_INI;    // los pinchos no se ven hasta que salen (ver pinchosIni)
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

// Update_Malo_Px_Wait: sin ICAD entre pasos (se mueve en cada llamada) pero en cada giro espera ICAD llamadas; el
// fotograma cambia siempre. Update_Malo_Px: un paso (y fotograma) cada ICAD+1 llamadas, sin espera en los giros.
// Horizontal 1 línea de X por paso, vertical 2 de Y. La dirección es MIRADA; DESP va de 0 a IDESP.
static void patrulla(Malo *m, bool espera)
{
    if (m->cad)
    {
        m->cad--;
        if (espera) siguienteSprite(m);
        return;
    }
    if (!espera)
    {
        siguienteSprite(m);
        m->cad = m->icad;
    }
    switch (m->mirada)
    {
    default:
    case DERECHA_MALO:
        if (m->idesp == m->desp) { m->mirada = IZQUIERDA_MALO; if (espera) m->cad = m->icad; }
        else { m->desp++; m->x++; }
        break;
    case IZQUIERDA_MALO:
        if (m->desp == 0) { m->mirada = DERECHA_MALO; if (espera) m->cad = m->icad; }
        else { m->desp--; m->x--; }
        break;
    case ARRIBA_MALO:
        if (m->desp == 0) { m->mirada = ABAJO_MALO; if (espera) m->cad = m->icad; }
        else { m->desp = (u8)(m->desp - 2); m->y = (u8)(m->y - 2); }
        break;
    case ABAJO_MALO:
        if (m->idesp == m->desp) { m->mirada = ARRIBA_MALO; if (espera) m->cad = m->icad; }
        else { m->desp = (u8)(m->desp + 2); m->y = (u8)(m->y + 2); }
        break;
    }
    if (espera) siguienteSprite(m);
}

// Update_Gota_Ini: SPR 2, tres pasos de animacion; al volver al principio pasa a caer (Update_Gota, SPR 0)
static void gotaIni(Malo *m)
{
    siguienteSprite(m);
    if (m->spr_a != 0) return;
    m->anim = ANIM_GOTA; m->spr = 0; m->upd = UPD_GOTA;
}

// Update_Gota: cae 2 lineas cada ICAD+1 llamadas hasta IDESP; al llegar, suena SND_GOTA y pasa a la salpicadura (SPR 10)
static void gotaCae(Malo *m)
{
    if (m->cad) { m->cad--; return; }
    m->cad = m->icad;
    if (m->idesp != m->desp)
    {
        m->y = (u8)(m->y + 2);
        m->desp = (u8)(m->desp + 2);
        return;
    }
    m->anim = ANIM_GOTA_FIN; m->spr = 10; m->upd = UPD_GOTA_FIN;
    if (salaMalos != 0) mundo.fx = SND_GOTA;     // animacion_fin_UG: CP PANTALLA_MENU
}

// Update_Gota_Fin: salpicadura de 11 pasos; al acabar, vuelve arriba (Y - IDESP, DESP 0) y a Update_Gota_Ini
static void gotaFin(Malo *m)
{
    siguienteSprite(m);
    if (m->spr_a != 0) return;
    m->anim = ANIM_GOTA_INI; m->spr = 2; m->upd = UPD_GOTA_INI;
    m->y = (u8)(m->y - m->idesp);
    m->desp = 0;
}

// Update_Pinchos_Ini: espera ICAD llamadas con los pinchos escondidos (no pinta nada: el original solo los dibuja en
// Update_Pinchos, incluido el ultimo paso, y la siguiente vez borra el fondo sin volver a pintarlos) y empieza a salir (CHECK_MATA)
static void pinchosIni(Malo *m)
{
    m->visible = 0;                     // sin Actualiza_Tabla_INT_*: se restaura el fondo y no se vuelve a pintar
    if (m->cad) { m->cad--; return; }
    m->cad = m->icad;
    m->upd = UPD_PINCHOS;
    m->checks |= 1 << CHECK_MATA;
}

// Update_Pinchos: anima SPR + 1 pasos; al volver al principio dejan de matar y vuelven a esperar
static void pinchos(Malo *m)
{
    m->visible = 1;
    siguienteSprite(m);
    if (m->spr_a != 0) return;
    m->checks &= (u8)~(1 << CHECK_MATA);
    m->upd = UPD_PINCHOS_INI;
}

// Flecha. Update_Flecha_Ini (solo la primera vez): anima FLECHA_INI (SPR 3) y al volver al principio dispara. Los
// Actualiza_Tabla_INT_* de cada rutina son los que pintan: las ramas que hacen RET sin ellos dejan el sprite sin pintar
// (visible = 0), como en los pinchos.
static void flechaDispara(Malo *m)
{
    m->checks |= 1 << CHECK_MATA;       // OR %01000000: solo mata mientras vuela
    m->anim = ANIM_FLECHA_MOV; m->spr = 0; m->upd = UPD_FLECHA;
}

static void flechaIni(Malo *m)
{
    m->visible = 1;
    if (m->cad) { m->cad--; return; }
    siguienteSprite(m);
    if (m->spr_a != 0) return;
    m->cad = m->icad;
    flechaDispara(m);
}

// Update_Flecha_Ini1 (las siguientes veces): cuenta ICAD llamadas escondida; se pinta al llegar a 1 y dispara con 0
static void flechaIni1(Malo *m)
{
    if (m->cad)
    {
        u8 antes = m->cad--;
        m->visible = antes == 1;
        return;
    }
    m->cad = m->icad;
    m->spr_a = 0;
    flechaDispara(m);
    m->visible = 1;
}

// Update_Flecha: avanza un pixel (CPC) por llamada hasta IDESP (derecha) o 0 (izquierda); al llegar, FLECHA_FIN (SPR 1)
static void flechaVuela(Malo *m)
{
    m->visible = 1;
    if (m->mirada == DERECHA_MALO)
    {
        if (m->desp != m->idesp) { m->x++; m->desp++; return; }
    }
    else if (m->desp != 0) { m->x--; m->desp--; return; }
    m->anim = ANIM_FLECHA_FIN; m->spr = 1; m->upd = UPD_FLECHA_FIN;
}

// Update_Flecha_Fin: 2 pasos; al acabar deja de matar (XOR), vuelve a su sitio sin pintarse y pasa a Update_Flecha_Ini1
static void flechaFin(Malo *m)
{
    siguienteSprite(m);
    if (m->spr_a != 0) { m->visible = 1; return; }
    m->checks ^= 1 << CHECK_MATA;
    m->anim = ANIM_FLECHA_INI; m->spr = 3; m->upd = UPD_FLECHA_INI1;
    if (m->mirada == DERECHA_MALO) { m->x = (u8)(m->x - m->idesp); m->desp = 0; }
    else { m->x = (u8)(m->x + m->idesp); m->desp = m->idesp; }
    m->visible = 0;
}

void malosUpdateUno(Malo *m)
{
    switch (m->upd)
    {
    case UPD_PX: patrulla(m, false); break;
    case UPD_PXWAIT: patrulla(m, true); break;
    case UPD_GOTA_INI: gotaIni(m); break;
    case UPD_GOTA: gotaCae(m); break;
    case UPD_GOTA_FIN: gotaFin(m); break;
    case UPD_PINCHOS_INI: pinchosIni(m); break;
    case UPD_PINCHOS: pinchos(m); break;
    case UPD_FLECHA_INI: flechaIni(m); break;
    case UPD_FLECHA_INI1: flechaIni1(m); break;
    case UPD_FLECHA: flechaVuela(m); break;
    case UPD_FLECHA_FIN: flechaFin(m); break;
    case UPD_PIEDRA: updatePiedra(m); break;
    case UPD_PIEDRA_CAYENDO: updatePiedraCayendo(m); break;
    default: break;
    }
}

// myInt3, myInt4 o myInt5 (nint 0, 1 o 2): un enemigo, SPRITE1-3 con Pas_Interrupcion impar y SPRITE4-6 con par
void malosUpdateInt(u8 nint, u8 pas_interrupcion)
{
    Malo *m = &malos[nint + ((pas_interrupcion & 1) ? 0 : 3)];
    if (!m->activo) return;
    malosUpdateUno(m);
    m->antx = m->x;
    m->anty = m->y;
    m->adesp = m->desp;
}

void malosUpdate(u8 pas_interrupcion)
{
    for (u8 n = 0; n < 3; n++) malosUpdateInt(n, pas_interrupcion);
}

// Imprime_Sprite_Pantalla: sin CHECK_SIMETRIA, mirando a la izquierda o arriba se usa el fotograma de +OFFSET_SPRITES
u8 maloFrame(const Malo *m)
{
    u16 n = (u16)(anim_ini[m->anim + 1] - anim_ini[m->anim]);
    u16 i = anim_ini[m->anim] + (m->spr_a < n ? m->spr_a : n - 1);
    bool izq = !(m->checks & (1 << CHECK_SIMETRIA)) && (m->mirada == IZQUIERDA_MALO || m->mirada == ARRIBA_MALO);
    return izq ? anim_izq[i] : anim_der[i];
}

// muere_por_puzzle (pieza mala del puzle 13): SPRITE2, SPRITE3 y SPRITE5 reciben CHECK_ACTIVAR
void malosActivaPuzzle13(void)
{
    malos[1].checks |= 1 << CHECK_ACTIVAR;
    malos[2].checks |= 1 << CHECK_ACTIVAR;
    malos[4].checks |= 1 << CHECK_ACTIVAR;
}
