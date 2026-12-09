// Pruebas en PC de codigo.c: secuencia Konami, reinicio al fallar y arranque si el fallo es el primer boton.
#include <stdio.h>
#include "codigo.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

static const u16 OK[] = {
    BUTTON_UP, BUTTON_UP, BUTTON_DOWN, BUTTON_DOWN,
    BUTTON_LEFT, BUTTON_RIGHT, BUTTON_LEFT, BUTTON_RIGHT,
    BUTTON_B, BUTTON_A
};

static void test_abre(void)
{
    Codigo c;
    codigoIni(&c);
    for (u8 i = 0; i < CODIGO_LEN - 1; i++)
        CHECK(codigoPaso(&c, OK[i]) == CODIGO_AVANCE && c.pos == i + 1);
    CHECK(codigoPaso(&c, OK[CODIGO_LEN - 1]) == CODIGO_OK && c.pos == 0);
}

static void test_a_medias(void)
{
    Codigo c;
    codigoIni(&c);
    CHECK(codigoPaso(&c, BUTTON_UP) == CODIGO_AVANCE);
    CHECK(codigoPaso(&c, BUTTON_UP) == CODIGO_AVANCE);
    CHECK(codigoPaso(&c, BUTTON_LEFT) == CODIGO_FALLO && c.pos == 0);   /* no es el primero */
    CHECK(codigoPaso(&c, BUTTON_A) == CODIGO_FALLO);                     /* a medias no abre */
}

static void test_reinicia_con_primero(void)
{
    Codigo c;
    codigoIni(&c);
    codigoPaso(&c, BUTTON_UP);
    codigoPaso(&c, BUTTON_UP);
    /* esperaba DOWN; llega UP (= primero) -> pos 1 */
    CHECK(codigoPaso(&c, BUTTON_UP) == CODIGO_AVANCE && c.pos == 1);
    CHECK(codigoPaso(&c, BUTTON_UP) == CODIGO_AVANCE && c.pos == 2);
}

static void test_nada(void)
{
    Codigo c;
    codigoIni(&c);
    CHECK(codigoPaso(&c, 0) == CODIGO_NADA && c.pos == 0);
}

static const u16 DEV[] = {
    BUTTON_DOWN, BUTTON_LEFT, BUTTON_DOWN, BUTTON_RIGHT, BUTTON_UP, BUTTON_UP,
    BUTTON_C, BUTTON_B, BUTTON_A, BUTTON_B, BUTTON_C, BUTTON_START
};

static void test_dev_abre(void)
{
    Codigo c;
    codigoIni(&c);
    for (u8 i = 0; i < CODIGO_DEV_LEN - 1; i++)
        CHECK(codigoDevPaso(&c, DEV[i]) == CODIGO_AVANCE && c.pos == i + 1);
    CHECK(codigoDevPaso(&c, DEV[CODIGO_DEV_LEN - 1]) == CODIGO_OK && c.pos == 0);
    /* se puede repetir (alterna el modo cada vez) */
    for (u8 i = 0; i < CODIGO_DEV_LEN - 1; i++) codigoDevPaso(&c, DEV[i]);
    CHECK(codigoDevPaso(&c, DEV[CODIGO_DEV_LEN - 1]) == CODIGO_OK);
}

static void test_dev_no_se_abre_por_error(void)
{
    Codigo c;
    codigoIni(&c);
    /* ni START mantenido, ni el Konami, ni la secuencia con un fallo en medio, ni a medias */
    for (u8 i = 0; i < 20; i++) CHECK(codigoDevPaso(&c, BUTTON_START) != CODIGO_OK);
    for (u8 i = 0; i < CODIGO_LEN; i++) CHECK(codigoDevPaso(&c, OK[i]) != CODIGO_OK);
    codigoIni(&c);
    for (u8 i = 0; i < CODIGO_DEV_LEN; i++)
        CHECK(codigoDevPaso(&c, i == 6 ? BUTTON_A : DEV[i]) != CODIGO_OK);       /* un fallo en medio */
    codigoIni(&c);
    for (u8 i = 0; i < CODIGO_DEV_LEN - 1; i++) CHECK(codigoDevPaso(&c, DEV[i]) != CODIGO_OK);   /* sin el ultimo */
}

static void test_dev_no_empieza_con_boton_de_menu(void)
{
    /* C, B, A y START confirman el menu: no pueden iniciar el codigo (si no, no se podria elegir con ellos) */
    Codigo c;
    codigoIni(&c);
    CHECK(codigoDevPaso(&c, BUTTON_C) == CODIGO_FALLO && c.pos == 0);
    CHECK(codigoDevPaso(&c, BUTTON_B) == CODIGO_FALLO && c.pos == 0);
    CHECK(codigoDevPaso(&c, BUTTON_A) == CODIGO_FALLO && c.pos == 0);
    CHECK(codigoDevPaso(&c, BUTTON_START) == CODIGO_FALLO && c.pos == 0);
}

static void test_konami_y_dev_independientes(void)
{
    Codigo k, d;
    codigoIni(&k); codigoIni(&d);
    for (u8 i = 0; i < CODIGO_LEN - 1; i++) { codigoPaso(&k, OK[i]); codigoDevPaso(&d, OK[i]); }
    CHECK(codigoPaso(&k, OK[CODIGO_LEN - 1]) == CODIGO_OK);
    CHECK(codigoDevPaso(&d, OK[CODIGO_LEN - 1]) != CODIGO_OK);
}

int main(void)
{
    test_dev_abre();
    test_dev_no_se_abre_por_error();
    test_dev_no_empieza_con_boton_de_menu();
    test_konami_y_dev_independientes();
    test_abre();
    test_a_medias();
    test_reinicia_con_primero();
    test_nada();
    if (fails) { printf("test_codigo: %d fallos de %d\n", fails, total); return 1; }
    printf("test_codigo: %d de %d pruebas bien\n", total, total);
    return 0;
}
