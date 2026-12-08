// Pruebas en PC de mapa.c: zonas, salas visitadas, posiciones y miniaturas. Necesita md/src/room_data.c
// (tools/export_md_room.py).
#include <stdio.h>
#include <string.h>
#include "mapa.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

static u32 tiles[MAPA_TILES_MAX * 8 + 8];
static u8 anchoT, altoT;

static u8 pix(int x, int y)
{
    u32 w = tiles[((y / 8) * anchoT + x / 8) * 8 + y % 8];
    return (w >> (28 - 4 * (x % 8))) & 15;
}

static int indice(u8 n, u8 variante)
{
    for (int i = 0; i < ROOM_COUNT; i++)
        if (room_numbers[i] == n && (room_variante[i] == ROOM_SIN_VARIANTE || room_variante[i] == variante)) return i;
    return -1;
}

// la sala n dibujada en la celda (col, fila) coincide con sus durezas; devuelve los pixeles distintos
static int distintos(u8 n, u8 variante, int col, int fila)
{
    int i = indice(n, variante), mal = 0;
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 32; x++)
        {
            u8 h = room_hard[i][y * 32 + x];
            u8 c = h == 1 ? MAPA_C_SOLIDO : h == 2 ? MAPA_C_MATA : MAPA_C_HUECO;
            if (pix(col * MAPA_CEL_W + 1 + x, fila * MAPA_CEL_H + 1 + y) != c) mal++;
        }
    return mal;
}

static int cuenta(u8 color)
{
    int k = 0;
    for (int y = 0; y < altoT * 8; y++)
        for (int x = 0; x < anchoT * 8; x++)
            if (pix(x, y) == color) k++;
    return k;
}

static void test_zonas(void)
{
    CHECK(mapaZona(1) == ZONA_TEMPLO && mapaZona(13) == ZONA_TEMPLO);
    CHECK(mapaZona(14) == ZONA_SELVA && mapaZona(26) == ZONA_SELVA);
    CHECK(mapaZona(30) == ZONA_HIELO && mapaZona(41) == ZONA_HIELO);
    CHECK(mapaZona(42) == ZONA_FUEGO && mapaZona(54) == ZONA_FUEGO);
    CHECK(mapaZona(0) == MAPA_NO_ZONA && mapaZona(27) == MAPA_NO_ZONA);
    CHECK(mapaZona(29) == MAPA_NO_ZONA && mapaZona(55) == MAPA_NO_ZONA && mapaZona(200) == MAPA_NO_ZONA);
}

static void test_visitas(void)
{
    mapaNueva();
    for (int n = 0; n < 256; n++) CHECK(!mapaVisitada(n));
    mapaVisita(7);
    mapaVisita(200);                        // fuera de rango: no hace nada
    for (int n = 0; n < 256; n++) CHECK(mapaVisitada(n) == (n == 7));
    mapaNueva();
    CHECK(!mapaVisitada(7));
}

static void test_disposicion(void)
{
    static const u8 ESPERADO[4][3] = {{13, 5, 5}, {13, 5, 5}, {12, 4, 3}, {12, 4, 8}};
    static const u8 SITIO[][3] = {{1, 0, 0}, {5, 1, 1}, {9, 3, 2}, {13, 4, 4}, {26, 4, 4}, {41, 3, 2}, {42, 0, 7}, {54, 3, 0}};
    int vistas = 0;
    for (u8 z = 0; z < 4; z++)
    {
        MapaSala s[MAPA_SALAS_ZONA];
        u8 cols, filas;
        u8 num = mapaDisposicion(z, s, &cols, &filas);
        CHECK(num == ESPERADO[z][0] && cols == ESPERADO[z][1] && filas == ESPERADO[z][2]);
        for (u8 i = 0; i < num; i++)
        {
            CHECK(s[i].n != 52);
            CHECK(mapaZona(s[i].n) == z);
            for (u8 j = i + 1; j < num; j++) CHECK(s[i].col != s[j].col || s[i].fila != s[j].fila);
            for (unsigned k = 0; k < sizeof(SITIO) / sizeof(SITIO[0]); k++)
                if (SITIO[k][0] == s[i].n) { CHECK(s[i].col == SITIO[k][1] && s[i].fila == SITIO[k][2]); vistas++; }
        }
    }
    CHECK(vistas == 8);
}

static void test_tamanos(void)
{
    static const u8 T[4][2] = {{22, 12}, {22, 12}, {17, 7}, {17, 18}};
    for (u8 z = 0; z < 4; z++)
    {
        memset(tiles, 0xEE, sizeof(tiles));
        mapaCompone(z, 0, 0, true, tiles, &anchoT, &altoT);
        CHECK(anchoT == T[z][0] && altoT == T[z][1]);
        CHECK(anchoT * altoT <= MAPA_TILES_MAX);
        CHECK(tiles[MAPA_TILES_MAX * 8] == 0xEEEEEEEE);     // no se sale del buffer
    }
}

static void test_compone(void)
{
    mapaNueva();
    mapaVisita(1);
    memset(tiles, 0xEE, sizeof(tiles));
    mapaCompone(ZONA_TEMPLO, 1, 0, false, tiles, &anchoT, &altoT);
    CHECK(distintos(1, 0, 0, 0) == 0);
    CHECK(pix(0, 0) == MAPA_C_MARCO && pix(MAPA_CEL_W - 1, MAPA_CEL_H - 1) == MAPA_C_MARCO);
    CHECK(cuenta(MAPA_C_MARCO) == 2 * MAPA_CEL_W + 2 * (MAPA_CEL_H - 2));
    CHECK(pix(17, MAPA_CEL_H + 9) == MAPA_C_FONDO);         // la sala 2, sin visitar

    mapaCompone(ZONA_TEMPLO, 0, 0, false, tiles, &anchoT, &altoT);
    CHECK(cuenta(MAPA_C_MARCO) == 0);

    mapaCompone(ZONA_TEMPLO, 2, 0, false, tiles, &anchoT, &altoT);     // actual sin visitar: ni sala ni marco
    CHECK(cuenta(MAPA_C_MARCO) == 0);

    mapaCompone(ZONA_TEMPLO, 1, 0, true, tiles, &anchoT, &altoT);
    CHECK(pix(17, MAPA_CEL_H + 9) != MAPA_C_FONDO);
    CHECK(distintos(13, 0, 4, 4) == 0);
}

static void test_variante(void)
{
    mapaNueva();
    mapaVisita(4);
    mapaCompone(ZONA_TEMPLO, 4, 2, false, tiles, &anchoT, &altoT);
    CHECK(indice(4, 2) != indice(4, 0));
    CHECK(distintos(4, 2, 0, 3) == 0);
}

int main(void)
{
    test_zonas();
    test_visitas();
    test_disposicion();
    test_tamanos();
    test_compone();
    test_variante();
    if (fails) { printf("test_mapa: %d fallos de %d\n", fails, total); return 1; }
    printf("test_mapa: %d de %d pruebas bien\n", total, total);
    return 0;
}
