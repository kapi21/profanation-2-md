#include "mapa.h"

#define MAPA_NUMEROS    56      // pantallas 0-55 del original

static u8 visitadas[MAPA_NUMEROS / 8];

void mapaNueva(void)
{
    for (u8 i = 0; i < sizeof(visitadas); i++) visitadas[i] = 0;
}

void mapaVisita(u8 n)
{
    if (n < MAPA_NUMEROS) visitadas[n >> 3] |= 1 << (n & 7);
}

bool mapaVisitada(u8 n)
{
    return n < MAPA_NUMEROS && (visitadas[n >> 3] & (1 << (n & 7)));
}

static const u8 ZONA_PRIMERA[4] = {1, 14, 30, 42};
static const u8 ZONA_ULTIMA[4] = {13, 26, 41, 54};
static const u8 ZONA_SALIDA[4] = {1, 14, 32, 46};      // fase_1..fase_4

u8 mapaZona(u8 n)
{
    for (u8 z = 0; z < 4; z++)
        if (n >= ZONA_PRIMERA[z] && n <= ZONA_ULTIMA[z]) return z;
    return MAPA_NO_ZONA;
}

// Indice en room_data de la pantalla n (las del puzle de colores, la copia de la variante); 255 = no esta
static u8 indice(u8 n, u8 variante)
{
    for (u8 i = 0; i < ROOM_COUNT; i++)
        if (room_numbers[i] == n && (room_variante[i] == ROOM_SIN_VARIANTE || room_variante[i] == variante)) return i;
    return 255;
}

u8 mapaDisposicion(u8 zona, MapaSala salas[MAPA_SALAS_ZONA], u8 *cols, u8 *filas)
{
    static const s8 DX[4] = {-1, 1, 0, 0}, DY[4] = {0, 0, -1, 1};       // izq, der, arr, aba (room_nav)
    s8 x[MAPA_SALAS_ZONA], y[MAPA_SALAS_ZONA];
    u8 num = 1;
    salas[0].n = ZONA_SALIDA[zona];
    x[0] = y[0] = 0;
    for (u8 i = 0; i < num; i++)            // en anchura: las salas puestas hacen de cola
    {
        u8 r = indice(salas[i].n, 0);       // las salidas no cambian con la variante
        if (r == 255) continue;
        for (u8 d = 0; d < 4; d++)
        {
            u8 n = room_nav[r][d], j = 0;
            if (mapaZona(n) != zona) continue;
            while (j < num && salas[j].n != n) j++;
            if (j < num || num >= MAPA_SALAS_ZONA) continue;
            salas[num].n = n;
            x[num] = x[i] + DX[d];
            y[num] = y[i] + DY[d];
            num++;
        }
    }
    s8 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    for (u8 i = 0; i < num; i++)
    {
        if (x[i] < x0) x0 = x[i];
        if (x[i] > x1) x1 = x[i];
        if (y[i] < y0) y0 = y[i];
        if (y[i] > y1) y1 = y[i];
    }
    for (u8 i = 0; i < num; i++) { salas[i].col = x[i] - x0; salas[i].fila = y[i] - y0; }
    *cols = x1 - x0 + 1;
    *filas = y1 - y0 + 1;
    return num;
}

static void punto(u32 *tiles, u8 anchoT, u16 x, u16 y, u8 color)
{
    u32 *w = &tiles[((y >> 3) * anchoT + (x >> 3)) * 8 + (y & 7)];
    u8 s = 28 - 4 * (x & 7);
    *w = (*w & ~((u32)15 << s)) | ((u32)color << s);
}

void mapaCompone(u8 zona, u8 actual, u8 variante, bool todas, u32 *tiles, u8 *anchoT, u8 *altoT)
{
    MapaSala salas[MAPA_SALAS_ZONA];
    u8 cols, filas;
    u8 num = mapaDisposicion(zona, salas, &cols, &filas);
    u8 an = (cols * MAPA_CEL_W + 7) >> 3, al = (filas * MAPA_CEL_H + 7) >> 3;
    *anchoT = an;
    *altoT = al;
    for (u16 i = 0; i < (u16)an * al * 8; i++) tiles[i] = 0;
    for (u8 i = 0; i < num; i++)
    {
        if (!todas && !mapaVisitada(salas[i].n)) continue;
        u8 r = indice(salas[i].n, variante);
        if (r == 255) continue;
        u16 cx = salas[i].col * MAPA_CEL_W, cy = salas[i].fila * MAPA_CEL_H;
        const u8 *h = room_hard[r];
        for (u8 y = 0; y < ROOM_H; y++)
            for (u8 x = 0; x < ROOM_W; x++, h++)    // 0 y 3 (objeto) = hueco: el mapa no marca objetos
                punto(tiles, an, cx + 1 + x, cy + 1 + y,
                      *h == 1 ? MAPA_C_SOLIDO : *h == 2 ? MAPA_C_MATA : MAPA_C_HUECO);
        if (salas[i].n != actual) continue;
        for (u8 x = 0; x < MAPA_CEL_W; x++)
        {
            punto(tiles, an, cx + x, cy, MAPA_C_MARCO);
            punto(tiles, an, cx + x, cy + MAPA_CEL_H - 1, MAPA_C_MARCO);
        }
        for (u8 y = 1; y < MAPA_CEL_H - 1; y++)
        {
            punto(tiles, an, cx, cy + y, MAPA_C_MARCO);
            punto(tiles, an, cx + MAPA_CEL_W - 1, cy + y, MAPA_C_MARCO);
        }
    }
}
