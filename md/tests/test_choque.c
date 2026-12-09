// Choque Abu-enemigos contra el original (tools/trace_choque.py).
// Cada fotograma trae el estado de SPRITE1-6 (activo, x, y, ancho, alto, checks) y, por cada posición de Abu,
// la máscara que devolvió rectangles_collide: bit 7 = muerte, bits 0-5 = CHECK_ACTIVAR nuevo en SPRITE1-6.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "malos.h"

static int fallos, pruebas;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO: " __VA_ARGS__); printf("\n"); } } while (0)

#define MAXPOS 128

static int salaDe(int n, int *aw, int *ah, int *npos, unsigned char pos[][2], int *nl, unsigned char *estado, unsigned char *mask)
{
    char ruta[80];
    sprintf(ruta, "../../ref/out/trazas/choque_sala%d.txt", n);
    FILE *f = fopen(ruta, "r");
    if (!f) { printf("falta traza de choque sala %d (%s); se sigue con las demas\n", n, ruta); fallos++; return 0; }
    char lin[4096];
    if (!fgets(lin, sizeof lin, f) || sscanf(lin, "# sala %*d abu %d %d posiciones %d", aw, ah, npos) != 3 || *npos < 1 || *npos > MAXPOS)
    { fclose(f); printf("cabecera mala %s\n", ruta); fallos++; return 0; }
    if (!fgets(lin, sizeof lin, f)) { fclose(f); fallos++; return 0; }
    char *p = lin;
    for (int i = 0; i < *npos; i++)
    {
        int x, y;
        while (*p == ' ' || *p == '#') p++;
        if (sscanf(p, "%d,%d", &x, &y) != 2) { fclose(f); printf("posiciones mal en %s\n", ruta); fallos++; return 0; }
        pos[i][0] = (unsigned char)x; pos[i][1] = (unsigned char)y;
        p = strchr(p, ' ');
        if (!p && i + 1 < *npos) { fclose(f); fallos++; return 0; }
    }
    *nl = 0;
    while (fgets(lin, sizeof lin, f))
    {
        int k, pas, v[6 * 6 + MAXPOS], nv = 0;
        char *q = lin;
        while (nv < 2 + 36 + *npos && sscanf(q, "%d", &v[nv]) == 1)
        {
            nv++;
            while (*q && *q != ' ') q++;
            while (*q == ' ') q++;
        }
        if (nv != 2 + 36 + *npos) break;
        unsigned char *e = estado + (*nl) * 36;
        unsigned char *m = mask + (*nl) * (*npos);
        for (int i = 0; i < 36; i++) e[i] = (unsigned char)v[2 + i];
        for (int i = 0; i < *npos; i++) m[i] = (unsigned char)v[2 + 36 + i];
        (void)k; (void)pas;
        (*nl)++;
        if (*nl >= 700) break;
    }
    fclose(f);
    return 1;
}

static void aplica(const unsigned char *e)
{
    for (int i = 0; i < 6; i++)
    {
        const unsigned char *g = e + i * 6;
        malos[i].activo = g[0];
        malos[i].x = g[1];
        malos[i].y = g[2];
        malos[i].ancho = g[3];
        malos[i].alto = g[4];
        malos[i].checks = g[5];
    }
}

static void trazaChoque(int n)
{
    int aw, ah, npos, nl = 0;
    unsigned char pos[MAXPOS][2];
    static unsigned char estado[700 * 36];
    static unsigned char mask[700 * MAXPOS];
    if (!salaDe(n, &aw, &ah, &npos, pos, &nl, estado, mask)) return;
    int mal = 0, muertes = 0, activ = 0;
    for (int f = 0; f < nl; f++)
    {
        const unsigned char *m = mask + f * npos;
        for (int p = 0; p < npos; p++)
        {
            if (m[p] & 0x80) muertes++;
            if (m[p] & 0x3f) activ++;
            aplica(estado + f * 36);
            unsigned char antes[6];
            for (int i = 0; i < 6; i++) antes[i] = malos[i].checks;
            bool muerte = malosChoque((unsigned char)n, pos[p][0], pos[p][1], (unsigned char)aw, (unsigned char)ah);
            unsigned char act = 0;
            for (int i = 0; i < 6; i++)
                if ((malos[i].checks & (1 << CHECK_ACTIVAR)) && !(antes[i] & (1 << CHECK_ACTIVAR))) act |= 1 << i;
            unsigned char esp = m[p];
            int bien = (muerte ? 0x80 : 0) == (esp & 0x80) && act == (esp & 0x3f);
            if (!bien && mal < 8)
                printf("  sala %d fotograma %d Abu (%u,%u): port muerte=%d act=%u, original muerte=%d act=%u\n",
                       n, f, pos[p][0], pos[p][1], muerte ? 1 : 0, act, (esp & 0x80) ? 1 : 0, esp & 0x3f);
            if (!bien) mal++;
        }
    }
    printf("  choque sala %2d: %d fotogramas, %d posiciones, %d muertes, %d activaciones, %d distintos\n",
           n, nl, npos, muertes, activ, mal);
    CHECK(nl > 50 && mal == 0, "choque de la sala %d", n);
}

int main(void)
{
    /* Prototipo: sala 1 (piedras) y sala 30 (zona 3, enemigos que matan). El resto, al escalar. */
    static const int salas[] = { 1, 30 };
    for (unsigned i = 0; i < sizeof salas / sizeof salas[0]; i++) trazaChoque(salas[i]);
    printf("test_choque: %d de %d pruebas bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
