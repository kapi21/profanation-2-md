// Pruebas en PC de md/src/malos.c. Necesita md/src/malos_data.c, statics_data.c, room_data.c (tools/export_md_*.py) y
// las trazas ref/out/trazas/piedra2.txt y piedra3.txt (tools/trace_piedra.py): una piedra de la pantalla 1 activada en el
// original, grabada fotograma a fotograma (Pas_Interrupcion, campos del sprite y MAPA_DUREZAS).
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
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


// Trazas de las salas (tools/trace_malos.py): la línea -1 es el estado de SPRITE1-6 al salir de Pinta_Pantalla (tal como
// lo deja Coge_Supersprites) y cada línea siguiente, el de después de un fotograma, con Abu parado. Se compara cada
// enemigo portado: primero la carga (malosCargaSala) y luego malosUpdate con el Pas_Interrupcion de antes de cada fotograma.
typedef struct { int k; unsigned pas; unsigned v[6][9]; } LineaS;   // x y spr spr_a desp cad mirada checks idesp

static int leeLineaS(FILE *f, LineaS *l)
{
    if (fscanf(f, "%d %u", &l->k, &l->pas) != 2) return 0;
    for (int i = 0; i < 6; i++) for (int j = 0; j < 9; j++) if (fscanf(f, "%u", &l->v[i][j]) != 1) return 0;
    return 1;
}

static int igualesS(const Malo *m, const unsigned *v)
{
    return m->x == v[0] && m->y == v[1] && m->spr == v[2] && m->spr_a == v[3] && m->desp == v[4] && m->cad == v[5] &&
           m->mirada == v[6] && m->checks == v[7] && m->idesp == v[8];
}

static void sincroniza(const LineaS *l, const int *vivo, int alt)
{
    for (int i = 0; i < 6; i++)
        if (vivo[i])
        {
            const unsigned *v = l->v[i];
            malos[i].x = (u8)v[0]; malos[i].y = (u8)v[1]; malos[i].spr = (u8)v[2]; malos[i].spr_a = (u8)v[3];
            malos[i].desp = (u8)v[4]; malos[i].cad = (u8)v[5]; malos[i].mirada = (u8)v[6]; malos[i].checks = (u8)v[7];
            malos[i].idesp = (u8)v[8];
            if (malos[i].upd >= UPD_FLECHA_INI)     // flecha: SPR 0 -> volando, 1 -> fin, 3 -> espera (Ini o Ini1, no se distingue: alt)
            {
                malos[i].upd = v[2] == 0 ? UPD_FLECHA : v[2] == 1 ? UPD_FLECHA_FIN : (alt >> i) & 1 ? UPD_FLECHA_INI : UPD_FLECHA_INI1;
                malos[i].anim = v[2] == 0 ? ANIM_FLECHA_MOV : v[2] == 1 ? ANIM_FLECHA_FIN : ANIM_FLECHA_INI;
            }
            else if (malos[i].upd >= UPD_PINCHOS_INI)    // pinchos: SPR_A != 0 -> saliendo; sin CHECK_MATA -> esperando; con MATA y SPR_A 0 no se distingue (alt)
                malos[i].upd = v[3] != 0 ? UPD_PINCHOS : !(v[7] & (1 << CHECK_MATA)) ? UPD_PINCHOS_INI : (alt >> i) & 1 ? UPD_PINCHOS : UPD_PINCHOS_INI;
            else if (malos[i].upd >= UPD_GOTA_INI)  // la rutina activa de la gota se deduce de SPR (2, 0 o 10)
            {
                malos[i].upd = v[2] == 2 ? UPD_GOTA_INI : v[2] == 0 ? UPD_GOTA : UPD_GOTA_FIN;
                malos[i].anim = v[2] == 2 ? ANIM_GOTA_INI : v[2] == 0 ? ANIM_GOTA : ANIM_GOTA_FIN;
            }
        }
}

// Cada fotograma se prueba por separado, partiendo del estado de la traza en la linea anterior: el emulador no cuenta
// los estados de espera del CPC, pierde interrupciones cuando un manejador tarda de mas y la fase de las seis
// interrupciones respecto al fotograma cambia. Se acepta el fotograma si alguna de las 6 fases (interrupcion con la que
// empieza; Pas_Interrupcion sube al final de myInt5) da el estado de la traza. Devuelve los fotogramas sin ninguna.
static int fase(int n, int s, int nl, const LineaS *ls, const int *vivo)
{
    int malF = 0;
    for (int k = s; k < nl; k++)
    {
        const LineaS *a = &ls[k - 1], *l = &ls[k];
        // un fotograma con interrupciones perdidas (Pas_Interrupcion no sube 1) y el siguiente no se cuentan
        if ((u8)(l->pas - a->pas) != 1 || (k >= 2 && (u8)(a->pas - ls[k - 2].pas) != 1)) continue;
        int bien = 0;
        for (int alt = 0; alt < 64 && !bien; alt++)     // alt: bit i = SPRITEi+1 ambiguo es Update_Pinchos
        for (int cuenta = 6; cuenta >= 1 && !bien; cuenta--)         // normalmente 6; con interrupciones perdidas, menos
            for (int off = 0; off < 6 && !bien; off++)
            {
                malosCargaSala((u8)n);
                sincroniza(a, vivo, alt);
                u8 pas = (u8)a->pas;
                for (int j = 0; j < cuenta; j++)
                {
                    int in = (off + j) % 6;
                    if (in >= 3) malosUpdateInt((u8)(in - 3), pas);
                    if (in == 5) pas = (u8)(pas + 1);
                }
                if (pas != (u8)l->pas) continue;
                bien = 1;
                for (int i = 0; i < 6; i++) if (vivo[i] && !igualesS(&malos[i], l->v[i])) bien = 0;
            }
        if (!bien)
        {
            if (malF < 4)
            {
                printf("  sala %d fotograma %d: sin ninguna fase que reproduzca el estado (Pas %u -> %u)\n", n, l->k, a->pas, l->pas);
                // detalle del mejor intento (fase off=0, cuenta=6, alt=0) para la tabla de diferencias
                malosCargaSala((u8)n);
                sincroniza(a, vivo, 0);
                u8 pas = (u8)a->pas;
                for (int j = 0; j < 6; j++)
                {
                    int in = j % 6;
                    if (in >= 3) malosUpdateInt((u8)(in - 3), pas);
                    if (in == 5) pas = (u8)(pas + 1);
                }
                static const char *cam[] = {"x", "y", "spr", "spr_a", "desp", "cad", "mirada", "checks", "idesp"};
                for (int i = 0; i < 6; i++) if (vivo[i] && !igualesS(&malos[i], l->v[i]))
                {
                    const unsigned *v = l->v[i];
                    unsigned port[9] = {malos[i].x, malos[i].y, malos[i].spr, malos[i].spr_a, malos[i].desp,
                                        malos[i].cad, malos[i].mirada, malos[i].checks, malos[i].idesp};
                    printf("    SPRITE%d upd=%d:", i + 1, malos[i].upd);
                    for (int j = 0; j < 9; j++) if (port[j] != v[j]) printf(" %s port=%u orig=%u", cam[j], port[j], v[j]);
                    printf("\n");
                }
            }
            malF++;
        }
    }
    return malF;
}

static void trazaSala(int n)
{
    char ruta[64], cab[256];
    sprintf(ruta, "../../ref/out/trazas/malos_sala%d.txt", n);
    FILE *f = fopen(ruta, "r");
    if (!f) { printf("falta traza sala %d (%s); se sigue con las demas\n", n, ruta); fallos++; return; }
    if (!fgets(cab, sizeof(cab), f)) { fclose(f); return; }
    static LineaS ls[1024];
    int nl = 0;
    while (nl < 1024 && leeLineaS(f, &ls[nl])) nl++;
    fclose(f);
    if (nl < 2) { printf("traza vacia %d\n", n); fallos++; return; }
    for (int i = 0; i < 128; i++) obj.durezas[i] = 0;
    mundo.durezas = obj.durezas;
    malosCargaSala((u8)n);
    int portados = 0, malCarga = 0, mal = 0, total = 0;
    int vivo[6];
    const LineaS *ini = &ls[0];
    for (int i = 0; i < 6; i++)
    {
        vivo[i] = malos[i].upd != UPD_NADA;
        if (!vivo[i]) continue;
        portados++;
        if (!igualesS(&malos[i], ini->v[i]))
        {
            if (malCarga < 3) printf("  sala %d SPRITE%d carga: port x=%d y=%d spr=%d desp=%d cad=%d mirada=%d chk=%d idesp=%d, original %u %u %u %u %u %u %u %u\n",
                                     n, i + 1, malos[i].x, malos[i].y, malos[i].spr, malos[i].desp, malos[i].cad, malos[i].mirada, malos[i].checks, malos[i].idesp,
                                     ini->v[i][0], ini->v[i][1], ini->v[i][2], ini->v[i][4], ini->v[i][5], ini->v[i][6], ini->v[i][7], ini->v[i][8]);
            malCarga++;
        }
    }
    // el original empieza a actualizar a los enemigos unos fotogramas despues de salir de Pinta_Pantalla (hasta que
    // pasa algo en la tabla de interrupciones): se arranca desde la linea anterior al primer cambio
    int s = 1;
    while (s < nl)
    {
        int cambia = 0;
        for (int i = 0; i < 6; i++) if (vivo[i] && !igualesS(&malos[i], ls[s].v[i])) cambia = 1;
        if (cambia) break;
        s++;
    }
    // Los primeros fotogramas tras Pinta_Pantalla (fundido) el emulador pierde o repite interrupciones y las fases de
    // los tres grupos no son regulares: se arranca 40 fotogramas despues, con el estado de la traza.
    if (s + 40 < nl) s += 40;
    mal = fase(n, s, nl, ls, vivo); total = nl - s;
    printf("  sala %2d: %d enemigos portados, carga distinta %d, %d fotogramas, %d enemigos-fotograma distintos\n", n, portados, malCarga, total, mal);
    CHECK(malCarga == 0 && mal == 0 && (total > 100 || !portados || s >= nl), "traza de la sala %d", n);
}

int main(void)
{
    // 1. Datos: la pantalla 1 tiene las piedras en SPRITE2 y SPRITE3
    malosCargaSala(1);
    CHECK(malos[1].activo && malos[2].activo && malos[1].upd == UPD_PIEDRA, "pantalla 1: SPRITE2 y SPRITE3 son piedras");
    CHECK(malos[0].activo && malos[0].upd == UPD_GOTA_INI && malos[0].spr == 2, "pantalla 1: SPRITE1 es la gota (Update_Gota_Ini, SPR 2)");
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

    // 5. Las trazas del original, fotograma a fotograma.
    // Zonas 1-4 con enemigos. Excluidas (dependen del jugador o no tienen sentido sin el guion):
    //   26 puzle 2; 27-29 intro; 39 puzle 3; 53 final; 54 sin enemigos; 55 final.
    // Si falta un fichero, trazaSala lo dice y sigue.
    static const int salas[] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
        14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
        30, 31, 32, 33, 34, 35, 36, 37, 38,
        40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52
    };
    traza(2);
    traza(3);
    for (unsigned i = 0; i < sizeof salas / sizeof salas[0]; i++) trazaSala(salas[i]);

    printf("test_malos: %d de %d pruebas bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
