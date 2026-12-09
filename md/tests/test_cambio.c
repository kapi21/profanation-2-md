// Cambios de pantalla de Abu contra el original (tools/trace_cambio.py).
// Cada línea es una llamada a Update_Prota: Abu en un borde, y el SPRITE0 y Pantalla_Siguiente que deja el original.
#include <stdio.h>
#include <string.h>
#include "prota.h"
#include "prota_data.h"
#include "room_data.h"
#include "objetos.h"

static int fallos, pruebas;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO: " __VA_ARGS__); printf("\n"); } } while (0)

static const char *DIR[] = {"izq", "der", "arr", "aba"};

static int indice(int sala)
{
    for (int i = 0; i < ROOM_COUNT; i++) if (room_numbers[i] == sala) return i;
    return -1;
}

static void traza(int sala)
{
    char ruta[80], lin[256];
    sprintf(ruta, "../../ref/out/trazas/cambio_sala%d.txt", sala);
    FILE *f = fopen(ruta, "r");
    if (!f) { printf("falta traza de cambio sala %d (%s); se sigue\n", sala, ruta); fallos++; return; }
    int nav[4];
    if (!fgets(lin, sizeof lin, f) || sscanf(lin, "# sala %*d nav %d %d %d %d", &nav[0], &nav[1], &nav[2], &nav[3]) != 4)
    { fclose(f); printf("cabecera mala %s\n", ruta); fallos++; return; }
    if (!fgets(lin, sizeof lin, f)) { fclose(f); fallos++; return; }
    int ix = indice(sala);
    CHECK(ix >= 0, "sala %d exportada", sala);
    if (ix < 0) { fclose(f); return; }
    for (int d = 0; d < 4; d++)
        CHECK(room_nav[ix][d] == nav[d], "sala %d nav %s: port %d, original %d", sala, DIR[d], room_nav[ix][d], nav[d]);
    int casos = 0, mal = 0;
    while (fgets(lin, sizeof lin, f))
    {
        int dir, x, y, tecla, checks, path, ofs, sig, ox, oantx, oy, oanty, mirada, ochecks, dspr, spr, spra, pas;
        if (sscanf(lin, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
                   &dir, &x, &y, &tecla, &checks, &path, &ofs, &sig, &ox, &oantx, &oy, &oanty, &mirada, &ochecks, &dspr, &spr, &spra, &pas) != 18)
            continue;
        memset(&prota, 0, sizeof prota);
        memset(&mundo, 0, sizeof mundo);
        prota.ancho = 4; prota.alto = 16;
        prota.x = prota.antx = (u8)x; prota.y = prota.anty = (u8)y;
        prota.checks = (u8)checks; prota.dspr = DSPR_REPOSO;
        prota.path = path == 255 ? NULL : prota_paths[path] + ofs;
        mundo.teclado0 = (u8)tecla;
        mundo.dificultad = mundo.semaforo = 2;
        mundo.pantalla_siguiente = 255;
        mundo.pas_interrupcion = (u8)pas;           /* el del original en esa llamada: Estado_Reposo mira su paridad */
        memcpy(mundo.nav, room_nav[ix], 4);
        objNuevaPartida();                           /* todos los objetos en su sitio (puertas cerradas) */
        objCargaSala((u8)sala, room_durezas[ix]);   /* como main.c: durezas de la sala + las de sus objetos (puertas...) */
        mundo.durezas = obj.durezas;
        protaUpdate();
        casos++;
        int bien = mundo.pantalla_siguiente == sig && prota.x == ox && prota.antx == oantx && prota.y == oy &&
                   prota.anty == oanty && prota.mirada == mirada && prota.checks == ochecks && prota.dspr == dspr &&
                   prota.spr == spr && prota.spr_a == spra;
        if (!bien && mal < 6)
            printf("  sala %d %s desde (%d,%d): port sig=%d x=%d y=%d chk=%d dspr=%d spr=%d/%d, original sig=%d x=%d y=%d chk=%d dspr=%d spr=%d/%d\n",
                   sala, DIR[dir], x, y, mundo.pantalla_siguiente, prota.x, prota.y, prota.checks, prota.dspr, prota.spr, prota.spr_a,
                   sig, ox, oy, ochecks, dspr, spr, spra);
        if (!bien) mal++;
    }
    fclose(f);
    printf("  cambio sala %2d: %d casos, %d distintos\n", sala, casos, mal);
    CHECK(casos > 0 && mal == 0, "cambio de la sala %d", sala);
}

int main(void)
{
    /* Salas portadas 1-54, sin la intro (27-29) ni la 55. La 255 de una salida también se compara. */
    static const int salas[] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
        21, 22, 23, 24, 25, 26, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
        41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54
    };
    for (unsigned i = 0; i < sizeof salas / sizeof salas[0]; i++) traza(salas[i]);
    printf("test_cambio: %d de %d pruebas bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
