#include "final.h"
#include "textos.h"

#define TERREMOTO       80      // igual que intro.c (50 cambios medidos)
#define ESPERA          160     // Espera_Ending: B=100 * ~1,6 cuadros
#define LETRA_CUADROS   6       // Scroll_Texto_STEC: espera_mucho_80 + wVb1
#define ANCHO_SCROLL    31

void finalIni(Final *f, bool repetida)
{
    f->paso = FINAL_TERR1;
    f->repetida = repetida;
    f->t = 0;
    f->letra = 0;
}

static bool esTerr(u8 p)
{
    return p == FINAL_TERR1 || p == FINAL_TERR2 || p == FINAL_TERR3 || p == FINAL_TERR4;
}

static bool esScroll(u8 p) { return p == FINAL_END1 || p == FINAL_END5; }

static bool esEsperaTexto(u8 p)
{
    return p == FINAL_PHANTIS || p == FINAL_END2 || p == FINAL_END21 || p == FINAL_CAMELOT
        || p == FINAL_END6 || p == FINAL_SALA55 || p == FINAL_END7 || p == FINAL_END8;
}

static u8 siguiente(Final *f)
{
    f->paso++;
    f->t = 0;
    f->letra = 0;
    return FINAL_EV_PASO;
}

u8 finalPaso(Final *f, u16 largo, bool a, bool start, bool tecla)
{
    if (start && f->repetida) return FINAL_EV_SALIR;
    if (f->paso >= FINAL_FIN) return 0;

    if (f->paso == FINAL_TECLA)
    {
        if (tecla || a || start) return siguiente(f);
        return 0;
    }

    /* A salta el paso en curso, menos en terremotos (como la intro) */
    if (a && !esTerr(f->paso)) return siguiente(f);

    u8 ev = 0;
    u16 dura;
    if (esScroll(f->paso))
    {
        if (f->t % LETRA_CUADROS == 0) { f->letra = f->t / LETRA_CUADROS; ev = FINAL_EV_LETRA; }
        dura = (largo + ANCHO_SCROLL) * LETRA_CUADROS;
    }
    else if (esTerr(f->paso)) dura = TERREMOTO;
    else if (esEsperaTexto(f->paso)) dura = ESPERA;
    else dura = 1;

    if (++f->t >= dura) ev |= siguiente(f);
    return ev;
}

bool finalTiembla(const Final *f)
{
    return esTerr(f->paso) && !((f->t * 5 / 8) & 1);
}

u8 finalSala(u8 paso) { return paso >= FINAL_SALA55 && paso < FINAL_FIN ? 55 : 0; }

u8 finalSprite(u8 paso)
{
    if (paso >= FINAL_PHANTIS && paso < FINAL_CAMELOT) return 1;
    if (paso >= FINAL_CAMELOT && paso < FINAL_SALA55) return 2;
    return 0;
}

bool finalFunde(u8 paso)
{
    return paso == FINAL_SALA55 || paso == FINAL_END8;
}

bool finalScroll(u8 paso) { return esScroll(paso); }

u8 finalTextoId(u8 paso)
{
    switch (paso)
    {
    case FINAL_END1:  return TX_END1;
    case FINAL_END2:  return TX_END2;
    case FINAL_END21: return TX_END21;
    case FINAL_END5:  return TX_END5;
    case FINAL_END6:  return TX_END6;
    case FINAL_END7:  return TX_END7;
    case FINAL_END8:  return TX_END8;
    default: return 255;
    }
}

u8 finalTextoX(u8 paso)
{
    /* BC #0818 -> X=0x18 bytes CPC = 3 tiles MD */
    return paso == FINAL_END6 ? 3 : 0;
}

u8 finalTextoY(u8 paso)
{
    /* BC #08xx -> ROOM_Y+1; BC #0000 -> ROOM_Y+0 */
    if (paso == FINAL_END7 || paso == FINAL_END8) return 0;
    if (paso == FINAL_END1 || paso == FINAL_END2 || paso == FINAL_END21 || paso == FINAL_END5 || paso == FINAL_END6)
        return 1;
    return 0;
}

/* ---- OUTTRO ---- */
#define OUTTRO_LETRA    6       // scroll_outtro = Scroll_Texto_STEC
#define OUTTRO_ANCHO    31
#define OUTTRO_GO       160     // misma espera que End (aprox. fade + texto)
#define OUTTRO_WAIT     80      // B=50 * ~1,6 cuadros

void outtroIni(Outtro *o) { o->paso = OUTTRO_SCROLL; o->t = 0; o->letra = 0; }

static u8 outSiguiente(Outtro *o)
{
    o->paso++;
    o->t = 0;
    o->letra = 0;
    return OUTTRO_EV_PASO;
}

u8 outtroPaso(Outtro *o, u16 largo)
{
    if (o->paso >= OUTTRO_FIN) return 0;
    u8 ev = 0;
    u16 dura;
    if (o->paso == OUTTRO_SCROLL)
    {
        if (o->t % OUTTRO_LETRA == 0) { o->letra = o->t / OUTTRO_LETRA; ev = OUTTRO_EV_LETRA; }
        dura = (largo + OUTTRO_ANCHO) * OUTTRO_LETRA;
    }
    else if (o->paso == OUTTRO_GAMEOVER) dura = OUTTRO_GO;
    else dura = OUTTRO_WAIT;
    if (++o->t >= dura) ev |= outSiguiente(o);
    return ev;
}
