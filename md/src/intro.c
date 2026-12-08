#include "intro.h"

#define ESPERA_FECHA    175     // Espera_Creditos y el fundido siguiente
#define LETRA_CUADROS   7       // Scroll_Texto: un caracter cada 7 cuadros
#define ANCHO_SCROLL    31      // al acabar el texto entran espacios hasta que sale entero
#define TERREMOTO       80      // 50 cambios de Offset_Terremoto, 1,6 cuadros cada uno
#define CAIDA           38      // Update_Prota_Intro: 3 lineas por cuadro, Y de 0 a 111
#define LINEAS_EN       (CAIDA + 19)
#define CREDITO         (LINEAS_EN + 171)

void introIni(Intro *in, bool repetida)
{
    in->paso = INTRO_FECHA;
    in->repetida = repetida;
    in->t = 0;
    in->letra = 0;
}

static bool telegrama(u8 paso) { return paso == INTRO_TELEGRAMA1 || paso == INTRO_TELEGRAMA2; }

static u8 siguiente(Intro *in)
{
    in->paso++;
    in->t = 0;
    return INTRO_EV_PASO;
}

u8 introPaso(Intro *in, u16 largo, bool a, bool start)
{
    if (start && in->repetida) return INTRO_EV_SALIR;
    if (in->paso >= INTRO_FIN) return 0;
    if (a && in->paso != INTRO_TERREMOTO) return siguiente(in);

    u8 ev = 0;
    u16 dura;
    if (telegrama(in->paso))
    {
        if (in->t % LETRA_CUADROS == 0) { in->letra = in->t / LETRA_CUADROS; ev = INTRO_EV_LETRA; }
        dura = (largo + ANCHO_SCROLL) * LETRA_CUADROS;
    }
    else if (in->paso == INTRO_TERREMOTO) dura = TERREMOTO;
    else if (in->paso >= INTRO_CREDITO0)
    {
        if (in->t == LINEAS_EN) ev = INTRO_EV_LINEAS;
        dura = CREDITO;
    }
    else dura = ESPERA_FECHA;
    if (++in->t >= dura) ev |= siguiente(in);
    return ev;
}

u8 introSala(u8 paso)
{
    if (paso < INTRO_TELEGRAMA1 || paso >= INTRO_FIN) return 0;
    if (paso < INTRO_CREDITO0) return 27;
    return ((paso - INTRO_CREDITO0) & 1) ? 29 : 28;
}

bool introFunde(u8 paso) { return paso != INTRO_TELEGRAMA2 && paso != INTRO_TERREMOTO; }

bool introAbu(const Intro *in, u8 *x, u8 *y)
{
    if (in->paso < INTRO_CREDITO0 || in->paso >= INTRO_FIN || in->t >= CAIDA) return 0;
    *x = ((in->paso - INTRO_CREDITO0) & 1) ? 48 : 12;
    *y = in->t * 3;
    return 1;
}

bool introTiembla(const Intro *in) { return in->paso == INTRO_TERREMOTO && !((in->t * 5 / 8) & 1); }
