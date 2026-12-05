// Pruebas en PC de md/src/malos.c. Necesita md/src/malos_data.c, statics_data.c, room_data.c (tools/export_md_*.py) y
// las trazas ref/out/trazas/piedra2.txt y piedra3.txt (tools/trace_piedra.py): una piedra de la pantalla 1 activada en el
// original, grabada fotograma a fotograma (Pas_Interrupcion, campos del sprite y MAPA_DUREZAS).
#include <stdio.h>
#include <string.h>
#include "malos.h"
#include "malos_data.h"
#include "objetos.h"
#include "prota.h"

static int fallos, pruebas;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO: " __VA_ARGS__); printf("\n"); } } while (0)

typedef struct { unsigned k, pas, x, y, spr, spr_a, desp, cad, checks, fin; unsigned dur[128]; } Linea;

static int leeLinea(FILE *f, Linea *l)
{
    if (fscanf(f, "%u %u %u %u %u %u %u %u %u %u", &l->k, &l->pas, &l->x, &l->y, &l->spr, &l->spr_a, &l->desp,
               &l->cad, &l->checks, &l->fin) != 10) return 0;
    for (int i = 0; i < 128; i++) if (fscanf(f, "%u", &l->dur[i]) != 1) return 0;
    return 1;
}

// Reproduce una traza: el estado del fotograma 0 (con CHECK_ACTIVAR puesto) y, en cada fotograma, malosUpdate con el
// Pas_Interrupcion de antes de sumarle 1. Compara todos los campos y las durezas.
static void traza(int n)
{
    char ruta[64];
    sprintf(ruta, "../../ref/out/trazas/piedra%d.txt", n);
    FILE *f = fopen(ruta, "r");
    if (!f) { printf("falta %s (tools/trace_piedra.py)\n", ruta); fallos++; return; }
    char cab[256];
    if (!fgets(cab, sizeof(cab), f)) { fclose(f); return; }
    Linea l, ant;
    if (!leeLinea(f, &ant)) { fclose(f); return; }
    malosCargaSala(1);
    Malo *m = &malos[n - 1];
    m->x = (u8)ant.x; m->y = (u8)ant.y; m->spr = (u8)ant.spr; m->spr_a = (u8)ant.spr_a; m->desp = (u8)ant.desp;
    m->cad = (u8)ant.cad; m->checks = (u8)ant.checks;
    for (int i = 0; i < 128; i++) obj.durezas[i] = (u8)ant.dur[i];
    mundo.durezas = obj.durezas;
    int total = 0, mal = 0, durMal = 0;
    while (leeLinea(f, &l))
    {
        malosUpdate((u8)ant.pas);
        total++;
        int bien = m->x == l.x && m->y == l.y && m->spr == l.spr && m->spr_a == l.spr_a && m->desp == l.desp &&
                   m->cad == l.cad && m->checks == l.checks && (m->anim == ANIM_PIEDRA_FIN) == (l.fin != 0);
        if (!bien)
        {
            if (mal < 5) printf("  piedra%d fotograma %u: port y=%d spr_a=%d desp=%d cad=%d, original y=%u spr_a=%u desp=%u cad=%u\n",
                                n, l.k, m->y, m->spr_a, m->desp, m->cad, l.y, l.spr_a, l.desp, l.cad);
            mal++;
        }
        for (int i = 0; i < 128; i++) if (obj.durezas[i] != l.dur[i]) { durMal++; break; }
        ant = l;
    }
    fclose(f);
    printf("  piedra%d: %d fotogramas, %d distintos, %d con durezas distintas\n", n, total, mal, durMal);
    CHECK(total > 100 && mal == 0 && durMal == 0, "traza piedra%d", n);
}

int main(void)
{
    // 1. Datos: la pantalla 1 tiene las piedras en SPRITE2 y SPRITE3
    malosCargaSala(1);
    CHECK(malos[1].activo && malos[2].activo && malos[1].upd == UPD_PIEDRA, "pantalla 1: SPRITE2 y SPRITE3 son piedras");
    CHECK(!malos[0].activo && !malos[3].activo, "los tipos sin portar no se activan");
    CHECK(malos[1].x == 22 && malos[1].y == 79 && malos[1].ancho == 6 && malos[1].alto == 16 && malos[1].cad == 3,
          "Coge_Supersprites de la piedra (22, 79), 6x16, CAD = ICAD = 3");

    // 2. Quieta, cada actualización pone pared en las dos columnas de debajo
    for (int i = 0; i < 128; i++) obj.durezas[i] = 0;
    mundo.durezas = obj.durezas;
    malosUpdateUno(&malos[1]);
    int pared = 0;
    for (int i = 0; i < 128; i++) pared += obj.durezas[i] != 0;
    CHECK(pared == 2 || pared == 1, "Update_Piedra pone 2 celdas de pared (%d bytes tocados)", pared);

    // 3. Choque: tocarla la activa (salvo en la pantalla 13); no mata
    malosCargaSala(1);
    CHECK(!malosChoque(1, 22, 64, 4, 16), "piedra: no mata");
    CHECK(malos[1].checks & (1 << CHECK_ACTIVAR), "Abu de pie encima (Y = 64: pies en la línea 79) la activa");
    malosCargaSala(1);
    malosChoque(1, 22, 63, 4, 16);
    CHECK(!(malos[1].checks & (1 << CHECK_ACTIVAR)), "Y = 63 no la toca (63 + 16 = 79 <= 79)");
    malosChoque(1, 28, 64, 4, 16);
    CHECK(!(malos[1].checks & (1 << CHECK_ACTIVAR)), "X = 28 no la toca (22 + 6 = 28)");
    malosChoque(1, 18, 64, 4, 16);
    CHECK(!(malos[1].checks & (1 << CHECK_ACTIVAR)), "X = 18 no la toca (18 + 4 = 22)");
    malosChoque(13, 22, 64, 4, 16);
    CHECK(!(malos[1].checks & (1 << CHECK_ACTIVAR)), "pantalla 13: no se activa");
    malos[1].checks |= 1 << CHECK_MATA;
    CHECK(malosChoque(1, 22, 64, 4, 16), "con CHECK_MATA, mata");

    // 4. Reparto: SPRITE1-3 con Pas_Interrupcion impar, SPRITE4-6 con par
    malosCargaSala(1);
    malos[1].checks |= 1 << CHECK_ACTIVAR;
    malosUpdate(2);
    CHECK(malos[1].upd == UPD_PIEDRA, "par: SPRITE2 no se actualiza");
    malosUpdate(3);
    CHECK(malos[1].upd == UPD_PIEDRA_CAYENDO && malos[1].spr == 25 && maloFrame(&malos[1]) == 0, "impar: se activa");

    // 5. Las trazas del original, fotograma a fotograma
    traza(2);
    traza(3);

    printf("test_malos: %d de %d pruebas bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
