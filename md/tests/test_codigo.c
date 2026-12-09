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

int main(void)
{
    test_abre();
    test_a_medias();
    test_reinicia_con_primero();
    test_nada();
    if (fails) { printf("test_codigo: %d fallos de %d\n", fails, total); return 1; }
    printf("test_codigo: %d de %d pruebas bien\n", total, total);
    return 0;
}
