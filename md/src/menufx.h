// MODO MD en el menú (extra de la MD, como titlefx.c de OPA): ondulación en los fundidos y un brillo que recorre el logo
// PROFANATION 2 del título cada ~4 s. Con MODO MD = no, nada de esto.
#pragma once
#include <genesis.h>

void waveFx(s8 k);              // gancho de menuFadeFx: brillo 0-8 (más oscuro, más onda); -1 = fin (scroll a 0)

void shineStart(void);          // con el fondo del título ya pintado; activa el modo sombra/brillo del VDP
void shineStop(void);           // fuera el brillo y el modo sombra/brillo
void shineTick(void);           // un paso (50 por segundo)
u8 shineSprites(u8 primero);    // pone los sprites de la franja desde el índice 'primero'; devuelve cuántos
void menuFxReset(void);         // al arrancar (SYS_reset no pone a cero las estaticas)
