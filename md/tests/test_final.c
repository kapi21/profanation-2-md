// Pruebas en PC de final.c: orden, duraciones (derivadas del asm + terremoto de la intro), sprites y botones.
#include <stdio.h>
#include "final.h"
#include "textos.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

static int es_terr(u8 p)
{
    return p == FINAL_TERR1 || p == FINAL_TERR2 || p == FINAL_TERR3 || p == FINAL_TERR4;
}

static void salta_a(Final *f, u8 paso, bool repetida)
{
    finalIni(f, repetida);
    while (f->paso < paso)
    {
        u8 p = f->paso;
        finalPaso(f, 3, !es_terr(p) && p != FINAL_TECLA, FALSE, p == FINAL_TECLA);
    }
}

static int dura(Final *f, u16 largo)
{
    int n = 0;
    while (n < 20000)
    {
        n++;
        if (finalPaso(f, largo, FALSE, FALSE, FALSE) & FINAL_EV_PASO) break;
    }
    return n;
}

static void test_secuencia(void)
{
    Final f;
    finalIni(&f, FALSE);
    CHECK(f.paso == FINAL_TERR1 && dura(&f, 0) == 80);
    CHECK(f.paso == FINAL_END1 && dura(&f, 10) == (10 + 31) * 6);
    CHECK(f.paso == FINAL_TERR2 && dura(&f, 0) == 80);
    CHECK(f.paso == FINAL_PHANTIS && dura(&f, 0) == 160);
    CHECK(f.paso == FINAL_END2 && dura(&f, 0) == 160);
    CHECK(f.paso == FINAL_END21 && dura(&f, 0) == 160);
    CHECK(f.paso == FINAL_END5 && dura(&f, 5) == (5 + 31) * 6);
    CHECK(f.paso == FINAL_TERR3 && dura(&f, 0) == 80);
    CHECK(f.paso == FINAL_CAMELOT && dura(&f, 0) == 160);
    CHECK(f.paso == FINAL_END6 && dura(&f, 0) == 160);
    CHECK(f.paso == FINAL_TERR4 && dura(&f, 0) == 80);
    CHECK(f.paso == FINAL_SALA55 && dura(&f, 0) == 160);
    CHECK(f.paso == FINAL_END7 && dura(&f, 0) == 160);
    CHECK(f.paso == FINAL_END8 && dura(&f, 0) == 160);
    CHECK(f.paso == FINAL_TECLA);
    CHECK(finalPaso(&f, 0, FALSE, FALSE, FALSE) == 0);
    CHECK(finalPaso(&f, 0, FALSE, FALSE, TRUE) & FINAL_EV_PASO);
    CHECK(f.paso == FINAL_FIN);
    CHECK(finalPaso(&f, 0, TRUE, FALSE, TRUE) == 0);
}

static void test_scroll(void)
{
    Final f;
    salta_a(&f, FINAL_END1, FALSE);
    int letras = 0;
    for (int i = 0; i < (4 + 31) * 6; i++)
    {
        u8 ev = finalPaso(&f, 4, FALSE, FALSE, FALSE);
        if (ev & FINAL_EV_LETRA) { CHECK(i == letras * 6 && f.letra == letras); letras++; }
    }
    CHECK(letras == 35);
}

static void test_botones(void)
{
    Final f;
    for (u8 p = FINAL_TERR1; p < FINAL_FIN; p++)
    {
        if (p == FINAL_TECLA) continue;
        salta_a(&f, p, FALSE);
        CHECK(finalPaso(&f, 3, FALSE, TRUE, FALSE) != FINAL_EV_SALIR && f.paso == p);
        bool terr = (p == FINAL_TERR1 || p == FINAL_TERR2 || p == FINAL_TERR3 || p == FINAL_TERR4);
        finalPaso(&f, 3, TRUE, FALSE, FALSE);
        CHECK(f.paso == (terr ? p : (u8)(p + 1)));
        salta_a(&f, p, TRUE);
        CHECK(finalPaso(&f, 3, FALSE, TRUE, FALSE) == FINAL_EV_SALIR);
    }
}

static void test_pantalla(void)
{
    CHECK(finalSala(FINAL_TERR1) == 0 && finalSala(FINAL_END6) == 0);
    CHECK(finalSala(FINAL_SALA55) == 55 && finalSala(FINAL_END8) == 55);
    CHECK(finalSprite(FINAL_END1) == 0);
    CHECK(finalSprite(FINAL_PHANTIS) == 1 && finalSprite(FINAL_END21) == 1);
    CHECK(finalSprite(FINAL_CAMELOT) == 2 && finalSprite(FINAL_END6) == 2);
    CHECK(finalSprite(FINAL_SALA55) == 0);
    CHECK(finalFunde(FINAL_SALA55) && finalFunde(FINAL_END8) && !finalFunde(FINAL_END2));
    CHECK(finalScroll(FINAL_END1) && finalScroll(FINAL_END5) && !finalScroll(FINAL_END2));
    CHECK(finalTextoId(FINAL_END1) == TX_END1 && finalTextoId(FINAL_END8) == TX_END8);
    CHECK(finalTextoId(FINAL_TERR1) == 255);
    CHECK(finalTextoX(FINAL_END6) == 3 && finalTextoX(FINAL_END2) == 0);
    CHECK(finalTextoY(FINAL_END7) == 0 && finalTextoY(FINAL_END2) == 1);

    Final f;
    salta_a(&f, FINAL_TERR1, FALSE);
    int cambios = 0;
    bool ant = FALSE;
    for (int i = 0; i < 80; i++)
    {
        if (finalTiembla(&f) != ant) { cambios++; ant = !ant; }
        finalPaso(&f, 0, FALSE, FALSE, FALSE);
    }
    CHECK(cambios == 50 && !ant && !finalTiembla(&f));
}

static void test_outtro(void)
{
    Outtro o;
    outtroIni(&o);
    CHECK(o.paso == OUTTRO_SCROLL);
    int n = 0;
    while (n < 20000) { n++; if (outtroPaso(&o, 10) & OUTTRO_EV_PASO) break; }
    CHECK(n == (10 + 31) * 6 && o.paso == OUTTRO_GAMEOVER);
    n = 0;
    while (n < 20000) { n++; if (outtroPaso(&o, 0) & OUTTRO_EV_PASO) break; }
    CHECK(n == 160 && o.paso == OUTTRO_ESPERA);
    n = 0;
    while (n < 20000) { n++; if (outtroPaso(&o, 0) & OUTTRO_EV_PASO) break; }
    CHECK(n == 80 && o.paso == OUTTRO_FIN);
    CHECK(outtroPaso(&o, 0) == 0);
}

int main(void)
{
    test_secuencia();
    test_scroll();
    test_botones();
    test_pantalla();
    test_outtro();
    if (fails) { printf("test_final: %d fallos de %d\n", fails, total); return 1; }
    printf("test_final: %d de %d pruebas bien\n", total, total);
    return 0;
}
