// Ejemplo de modulo de logica sin SGDK: se compila igual en la ROM y en PC (md/tests, gcc -DHOST_TEST).
// Un modulo por enemigo o sistema, con la regla del original comentada (direccion de la rutina, tabla...).
#pragma once
#ifdef HOST_TEST
#include <stdint.h>
#include <stdbool.h>
typedef int16_t s16; typedef uint16_t u16; typedef uint8_t u8; typedef int32_t s32; typedef uint32_t u32;
#else
#include <genesis.h>
#endif

// Contador que da la vuelta: ejemplo de rutina portada (sustituir por la primera rutina real).
typedef struct
{
    u16 t;
    u16 period;
} Ticker;

void tickerInit(Ticker *k, u16 period);
// Devuelve true en el frame en que se completa un periodo.
bool tickerStep(Ticker *k);
