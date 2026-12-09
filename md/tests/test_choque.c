// Choque Abu-enemigos contra el original (tools/trace_choque.py).
// Cada fotograma trae el estado de SPRITE1-6 (activo, x, y, ancho, alto, checks) y, por cada posición de Abu,
// la máscara que devolvió rectangles_collide: bit 7 = muerte, bits 0-5 = CHECK_ACTIVAR nuevo en SPRITE1-6.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "malos.h"
#include "salas_enemigos.h"

static int fallos, pruebas;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO: " __VA_ARGS__); printf("\n"); } } while (0)

#define MAXPOS 128
#define MAXEXTRA 64
#define MAXFOT 700

static int salaDe(int n, int *aw, int *ah, int *npos, unsigned char pos[][2], int *nl, unsigned char *estado, unsigned char *mask,
                  unsigned char *en, unsigned char *exy, unsigned char *em)
{
    char ruta[80];
    sprintf(ruta, "../../ref/out/trazas/choque_sala%d.txt", n);
    FILE *f = fopen(ruta, "r");
    if (!f) { printf("falta traza de choque sala %d (%s); se sigue con las demas\n", n, ruta); fallos++; return 0; }
    char lin[8192];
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
        int v[2 + 36 + MAXPOS + 1 + MAXEXTRA * 3], nv = 0;
        char *q = lin;
        int tope = 2 + 36 + MAXPOS + 1 + MAXEXTRA * 3;
        while (nv < tope && sscanf(q, "%d", &v[nv]) == 1)
        {
            nv++;
            while (*q && *q != ' ') q++;
            while (*q == ' ') q++;
        }
        if (nv < 2 + 36 + *npos + 1) break;
        int nextra = v[2 + 36 + *npos];
        if (nextra < 0 || nextra > MAXEXTRA || nv != 2 + 36 + *npos + 1 + nextra * 3) break;
        unsigned char *e = estado + (*nl) * 36;
        unsigned char *m = mask + (*nl) * (*npos);
        for (int i = 0; i < 36; i++) e[i] = (unsigned char)v[2 + i];
        for (int i = 0; i < *npos; i++) m[i] = (unsigned char)v[2 + 36 + i];
        en[*nl] = (unsigned char)nextra;
        for (int i = 0; i < nextra; i++)
        {
            int b = 2 + 36 + *npos + 1 + i * 3;
            exy[(*nl) * MAXEXTRA * 2 + i * 2] = (unsigned char)v[b];
            exy[(*nl) * MAXEXTRA * 2 + i * 2 + 1] = (unsigned char)v[b + 1];
            em[(*nl) * MAXEXTRA + i] = (unsigned char)v[b + 2];
        }
        (*nl)++;
        if (*nl >= MAXFOT) break;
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

/* rectangles_collide: solape estricto, aritmética de 8 bits. Sirve para contar toques en la sala 13. */
static int solapa(unsigned char mx, unsigned char my, unsigned char man, unsigned char mal,
                  unsigned char x, unsigned char y, unsigned char aw, unsigned char ah)
{
    if (mx >= (unsigned char)(x + aw)) return 0;
    if (x >= (unsigned char)(mx + man)) return 0;
    if (my >= (unsigned char)(y + ah)) return 0;
    if (y >= (unsigned char)(my + mal)) return 0;
    return 1;
}

static int compara(int n, int f, unsigned char x, unsigned char y, unsigned char aw, unsigned char ah,
                   const unsigned char *est, unsigned char esp, int *mal, int *muertes, int *activ, int *toques13)
{
    int toca = 0;
    for (int i = 0; i < 6; i++)
    {
        const unsigned char *g = est + i * 6;
        if (g[0] && solapa(g[1], g[2], g[3], g[4], x, y, aw, ah)) toca = 1;
    }
    if (n == 13 && toca)
    {
        (*toques13)++;
        if (esp & 0xBF) (*mal)++;   /* el original no mata ni activa: lo hace el puzle */
    }
    if (esp & 0x80) (*muertes)++;
    if (esp & 0x3f) (*activ)++;
    aplica(est);
    unsigned char antes[6];
    for (int i = 0; i < 6; i++) antes[i] = malos[i].checks;
    bool muerte = malosChoque((unsigned char)n, x, y, aw, ah);
    unsigned char act = 0;
    for (int i = 0; i < 6; i++)
        if ((malos[i].checks & (1 << CHECK_ACTIVAR)) && !(antes[i] & (1 << CHECK_ACTIVAR))) act |= 1 << i;
    int bien = (muerte ? 0x80 : 0) == (esp & 0x80) && act == (esp & 0x3f);
    if (!bien && *mal < 8)
        printf("  sala %d fotograma %d Abu (%u,%u): port muerte=%d act=%u, original muerte=%d act=%u\n",
               n, f, x, y, muerte ? 1 : 0, act, (esp & 0x80) ? 1 : 0, esp & 0x3f);
    if (!bien) (*mal)++;
    return 0;
}

static void trazaChoque(int n)
{
    int aw, ah, npos, nl = 0;
    unsigned char pos[MAXPOS][2];
    static unsigned char estado[MAXFOT * 36];
    static unsigned char mask[MAXFOT * MAXPOS];
    static unsigned char en[MAXFOT];
    static unsigned char exy[MAXFOT * MAXEXTRA * 2];
    static unsigned char em[MAXFOT * MAXEXTRA];
    if (!salaDe(n, &aw, &ah, &npos, pos, &nl, estado, mask, en, exy, em)) return;
    /* H Ppal.asm: LD DE,#0410 antes de Inicializa_Sprite. El port lo copia en main.c (prota.ancho/alto). */
    CHECK(aw == 4 && ah == 16, "sala %d: Abu mide 4x16 (salto y agachado no cambian la caja)", n);
    int mal = 0, muertes = 0, activ = 0, toques13 = 0, bordes = 0;
    for (int f = 0; f < nl; f++)
    {
        const unsigned char *est = estado + f * 36;
        const unsigned char *m = mask + f * npos;
        for (int p = 0; p < npos; p++)
            compara(n, f, pos[p][0], pos[p][1], (unsigned char)aw, (unsigned char)ah, est, m[p], &mal, &muertes, &activ, &toques13);
        for (int e = 0; e < en[f]; e++)
        {
            bordes++;
            compara(n, f, exy[f * MAXEXTRA * 2 + e * 2], exy[f * MAXEXTRA * 2 + e * 2 + 1],
                    (unsigned char)aw, (unsigned char)ah, est, em[f * MAXEXTRA + e], &mal, &muertes, &activ, &toques13);
        }
    }
    printf("  choque sala %2d: %d fotogramas, %d posiciones + %d bordes, %d muertes, %d activaciones, %d distintos\n",
           n, nl, npos, bordes, muertes, activ, mal);
    CHECK(nl > 50 && mal == 0, "choque de la sala %d", n);
    if (n == 13)
        CHECK(toques13 > 0 && mal == 0, "sala 13: Abu toca piedras (%d) y ni mueren ni se activan", toques13);
}

int main(void)
{
    for (unsigned i = 0; i < SALAS_ENEMIGOS_N; i++) trazaChoque(SALAS_ENEMIGOS[i]);
    printf("test_choque: %d de %d pruebas bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
