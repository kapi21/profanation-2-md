// Pruebas en PC del modulo de ejemplo. Copiar el patron para cada modulo nuevo y anadirlo a run.bat.
#include <stdio.h>
#include "logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main(void)
{
    Ticker k;
    tickerInit(&k, 3);
    CHECK(!tickerStep(&k));
    CHECK(!tickerStep(&k));
    CHECK(tickerStep(&k));
    CHECK(k.t == 0);
    CHECK(!tickerStep(&k));

    if (fails) { printf("test_logic: %d fallos\n", fails); return 1; }
    printf("test_logic: OK\n");
    return 0;
}
