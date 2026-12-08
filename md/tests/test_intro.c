// Pruebas en PC de intro.c: orden y duraciones de la intro (medidas en el original), Abu, terremoto y botones.
#include <stdio.h>
#include "intro.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

static void salta_a(Intro *in, u8 paso, bool repetida)
{
    introIni(in, repetida);
    while (in->paso < paso) introPaso(in, 3, in->paso != INTRO_TERREMOTO, FALSE);
}

static int dura(Intro *in, u16 largo)       /* llamadas hasta EV_PASO, sin botones */
{
    int n = 0;
    while (n < 5000) { n++; if (introPaso(in, largo, FALSE, FALSE) & INTRO_EV_PASO) break; }
    return n;
}

static void test_secuencia(void)
{
    Intro in;
    introIni(&in, FALSE);
    CHECK(in.paso == INTRO_FECHA && dura(&in, 0) == 175);
    CHECK(in.paso == INTRO_TEMPLO && dura(&in, 0) == 175);
    CHECK(in.paso == INTRO_TELEGRAMA1 && dura(&in, 10) == (10 + 31) * 7);
    CHECK(in.paso == INTRO_TELEGRAMA2 && dura(&in, 5) == (5 + 31) * 7);
    CHECK(in.paso == INTRO_TERREMOTO && dura(&in, 0) == 80);
    for (int c = 0; c < 7; c++) CHECK(in.paso == INTRO_CREDITO0 + c && dura(&in, 0) == 228);
    CHECK(in.paso == INTRO_FIN);
    CHECK(introPaso(&in, 0, TRUE, FALSE) == 0 && in.paso == INTRO_FIN);
}

static void test_telegrama(void)
{
    Intro in;
    salta_a(&in, INTRO_TELEGRAMA1, FALSE);
    int letras = 0;
    for (int i = 0; i < (3 + 31) * 7; i++)
    {
        u8 ev = introPaso(&in, 3, FALSE, FALSE);
        if (ev & INTRO_EV_LETRA) { CHECK(i == letras * 7 && in.letra == letras); letras++; }
    }
    CHECK(letras == 34);
}

static void test_credito(void)
{
    Intro in;
    u8 x, y;
    salta_a(&in, INTRO_CREDITO0, FALSE);
    int lineas = -1, veces = 0;
    for (int i = 0; i < 227; i++)
    {
        bool ve = introAbu(&in, &x, &y);
        CHECK(ve == (i < 38));
        if (ve) CHECK(x == 12 && y == i * 3);
        if (introPaso(&in, 0, FALSE, FALSE) & INTRO_EV_LINEAS) { lineas = i; veces++; }
    }
    CHECK(veces == 1 && lineas == 57);
    salta_a(&in, INTRO_CREDITO0 + 1, FALSE);
    CHECK(introAbu(&in, &x, &y) && x == 48);
}

static void test_botones(void)
{
    Intro in;
    for (u8 p = INTRO_FECHA; p < INTRO_FIN; p++)
    {
        salta_a(&in, p, FALSE);                 /* primera vez: Start no hace nada */
        CHECK(introPaso(&in, 3, FALSE, TRUE) != INTRO_EV_SALIR && in.paso == p);
        introPaso(&in, 3, TRUE, FALSE);         /* A: uno mas, menos en el terremoto */
        CHECK(in.paso == (p == INTRO_TERREMOTO ? p : p + 1));
        salta_a(&in, p, TRUE);
        CHECK(introPaso(&in, 3, FALSE, TRUE) == INTRO_EV_SALIR);
    }
}

static void test_pantalla(void)
{
    static const u8 SALA[] = {0, 0, 27, 27, 27, 28, 29, 28, 29, 28, 29, 28};
    for (u8 p = 0; p < INTRO_FIN; p++)
    {
        CHECK(introSala(p) == SALA[p]);
        CHECK(introFunde(p) == (p != INTRO_TELEGRAMA2 && p != INTRO_TERREMOTO));
    }
    CHECK(introFunde(INTRO_FIN));
    Intro in;
    salta_a(&in, INTRO_TERREMOTO, FALSE);
    int cambios = 0;
    bool ant = FALSE;
    for (int i = 0; i < 80; i++)
    {
        if (introTiembla(&in) != ant) { cambios++; ant = !ant; }
        introPaso(&in, 0, FALSE, FALSE);
    }
    CHECK(cambios == 50 && !ant && !introTiembla(&in));
}

int main(void)
{
    test_secuencia();
    test_telegrama();
    test_credito();
    test_botones();
    test_pantalla();
    if (fails) { printf("test_intro: %d fallos de %d\n", fails, total); return 1; }
    printf("test_intro: %d de %d pruebas bien\n", total, total);
    return 0;
}
