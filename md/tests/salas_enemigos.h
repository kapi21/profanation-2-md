// Salas con enemigos que se comparan contra el original (movimiento y choque).
// Fuera: 26 puzle 2, 27-29 intro, 39 puzle 3, 53 final, 54 sin enemigos, 55 final.
#pragma once
static const int SALAS_ENEMIGOS[] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
    14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
    30, 31, 32, 33, 34, 35, 36, 37, 38,
    40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52
};
#define SALAS_ENEMIGOS_N (sizeof SALAS_ENEMIGOS / sizeof SALAS_ENEMIGOS[0])
