// Guion de la intro (INTRO_Chorra_Celemin, H Intro.asm), paso a paso a 50 Hz. Sin SGDK: se compila igual en la ROM y en
// PC (md/tests/test_intro.c). Lo pinta intro_md.c. Duraciones medidas en el emulador del original.
#pragma once
#include "opciones.h"

enum
{
    INTRO_FECHA, INTRO_TEMPLO, INTRO_TELEGRAMA1, INTRO_TELEGRAMA2, INTRO_TERREMOTO,
    INTRO_CREDITO0, INTRO_FIN = INTRO_CREDITO0 + 7
};

#define INTRO_EV_PASO    1      // cambia de paso (in->paso ya es el nuevo)
#define INTRO_EV_LETRA   2      // telegrama: entra la letra in->letra
#define INTRO_EV_LINEAS  4      // credito: pintar las tres lineas
#define INTRO_EV_SALIR   8      // Start en la repeticion

typedef struct
{
    u8 paso;
    bool repetida;              // desde «ver intro»: Start sale
    u16 t;                      // llamadas hechas en este paso
    u16 letra;
} Intro;

void introIni(Intro *in, bool repetida);
u8 introPaso(Intro *in, u16 largo, bool a, bool start);   // largo: del telegrama en curso; a, start: flancos
u8 introSala(u8 paso);                      // 0 (negro), 27, 28 o 29
bool introFunde(u8 paso);                   // al entrar en el paso hay fundido
bool introAbu(const Intro *in, u8 *x, u8 *y);             // FALSE: no se ve (x en bytes, y en lineas)
bool introTiembla(const Intro *in);         // sala desplazada 8 px
