// Pruebas en PC del prota (md/src/prota.c): reproduce, paso a paso, las trazas del original grabadas en el Z80
// emulado (tools/trace_prota.py -> tools/export_md_prota.py -> ref/out/trazas/trazas.txt). En cada paso se pone el
// estado de entrada, se llama a protaUpdate y se compara el de salida con el del original.
#include <stdio.h>
#include <string.h>
#include "prota.h"
#include "prota_data.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

static const char *NOMBRES[15] = {"id", "ancho", "alto", "x", "antx", "y", "anty", "dspr", "spr", "spr_a",
                                  "mirada", "path_id", "path_ofs", "checks", "vidas"};

static void pon(const int *v)
{
    prota.id = v[0]; prota.ancho = v[1]; prota.alto = v[2]; prota.x = v[3]; prota.antx = v[4];
    prota.y = v[5]; prota.anty = v[6]; prota.dspr = v[7]; prota.spr = v[8]; prota.spr_a = v[9];
    prota.mirada = v[10]; prota.path = v[11] == 255 ? NULL : prota_paths[v[11]] + v[12];
    prota.checks = v[13]; prota.vidas = v[14];
}

static void lee(int *v)
{
    v[0] = prota.id; v[1] = prota.ancho; v[2] = prota.alto; v[3] = prota.x; v[4] = prota.antx;
    v[5] = prota.y; v[6] = prota.anty; v[7] = prota.dspr; v[8] = prota.spr; v[9] = prota.spr_a;
    v[10] = prota.mirada; v[11] = 255; v[12] = 0;
    for (int i = 0; i < PROTA_PATH_NUM && prota.path; i++)
    {
        // el puntero pertenece a la tabla i si está entre su inicio y su 255
        const u8 *p = prota_paths[i];
        int n = 0;
        while (p[n] != 255) n += 2;
        if (prota.path >= p && prota.path <= p + n) { v[11] = i; v[12] = (int)(prota.path - p); }
    }
    v[13] = prota.checks; v[14] = prota.vidas;
}

// Unas pruebas sueltas de las rutinas, sin trazas
static void pruebas_sueltas(void)
{
    static u8 dur[128];
    memset(dur, 0, sizeof(dur));
    mundo.durezas = dur;
    dur[8 * 2 + 0] = 0x40;                      // fila 2, tiles 0-3: pareja 0 = 01 (tile 0)
    CHECK(protaLeeDurezas(16, 0) == BIT_TOTAL);
    CHECK(protaLeeDurezas(23, 1) == BIT_TOTAL); // mismo tile (X 0-1, Y 16-23)
    CHECK(protaLeeDurezas(16, 2) == 0);
    dur[8 * 2 + 0] = 0x08;                      // pareja 2 (bits 3-2) = 10: es el tile 1 (columnas 1 y 2 cambiadas)
    CHECK(protaLeeDurezas(16, 2) == BIT_MATAN);
    CHECK(protaLeeDurezas(16, 4) == 0);

    memset(&prota, 0, sizeof(prota));
    mundo.dificultad = 2; mundo.semaforo = 0; mundo.tablas = 0;
    prota.checks = 1 << CHECK_REPOSO;
    protaUpdate();                              // semáforo 0 -> 1: no actualiza
    CHECK(mundo.semaforo == 1 && mundo.tablas == 1);
    protaUpdate();
    CHECK(mundo.semaforo == 2);

    // Caída que acaba a media fila (las trazas de la pantalla 1 caen siempre de 8 en 8): Ajusta_Sprite la lleva
    // a la fila siguiente y aterriza.
    memset(dur, 0, sizeof(dur));
    dur[8 * 7 + 0] = 0x55;                      // suelo en la fila de tiles 7 (Y 56-63), tiles 0-3
    memset(&prota, 0, sizeof(prota));
    prota.ancho = 4; prota.alto = 16; prota.x = 0; prota.y = 30;
    mundo.semaforo = mundo.dificultad = 2; mundo.teclado0 = 0;
    protaUpdate();                              // cae a 38, ve el suelo a 8 y se ajusta a 40
    CHECK(prota.y == 40);
    CHECK(prota.checks == (1 << CHECK_AGACHAR) && prota.dspr == DSPR_AGACHAR);

    // God mode (mundo.invulnerable, extra de la MD): cayendo sobre pinchos (dureza que mata) se muere; invulnerable,
    // aterriza encima como en un suelo.
    for (int inv = 0; inv < 2; inv++)
    {
        memset(dur, 0, sizeof(dur));
        dur[8 * 7 + 0] = 0xAA;                  // pinchos en la fila de tiles 7, tiles 0-3
        memset(&prota, 0, sizeof(prota));
        prota.ancho = 4; prota.alto = 16; prota.x = 0; prota.y = 32;
        mundo.semaforo = mundo.dificultad = 2; mundo.teclado0 = 0; mundo.invulnerable = (u8)inv;
        for (int i = 0; i < 4 && !(prota.checks & (1 << CHECK_MUERTE)); i++)
        {
            mundo.semaforo = mundo.dificultad;
            protaUpdate();
        }
        if (inv) CHECK(prota.y == 40 && !(prota.checks & (1 << CHECK_MUERTE)) && (prota.checks & (1 << CHECK_AGACHAR)));
        else CHECK(prota.checks & (1 << CHECK_MUERTE));
    }
    mundo.invulnerable = 0;
}

int main(int argc, char **argv)
{
    pruebas_sueltas();

    const char *ruta = argc > 1 ? argv[1] : "..\\..\\ref\\out\\trazas\\trazas.txt";
    FILE *f = fopen(ruta, "r");
    if (!f)
    {
        printf("test_prota: falta %s (py -3.11 tools/trace_prota.py && py -3.11 tools/export_md_prota.py)\n", ruta);
        return 1;
    }
    static u8 durezas[16][128];
    char sec[64] = "";
    int ndur = 0, pasos = 0, malos = 0, malos_sec = 0, pasos_sec = 0;
    char tipo;
    while (fscanf(f, " %c", &tipo) == 1)
    {
        if (tipo == 'N')
        {
            if (sec[0]) printf("  %-24s %4d pasos, %d distintos\n", sec, pasos_sec, malos_sec);
            if (fscanf(f, "%63s %d", sec, &ndur) != 2 || ndur > 16) { printf("trazas.txt mal formado\n"); return 1; }
            ndur = 0; malos_sec = pasos_sec = 0;
        }
        else if (tipo == 'D')
        {
            for (int i = 0; i < 128; i++) { int b; if (fscanf(f, "%d", &b) != 1) return 1; durezas[ndur][i] = (u8)b; }
            ndur++;
        }
        else if (tipo == 'P')
        {
            int v[10 + 15 + 15 + 2];
            for (int i = 0; i < 42; i++) if (fscanf(f, "%d", &v[i]) != 1) { printf("trazas.txt mal formado\n"); return 1; }
            int frame = v[0];
            mundo.durezas = durezas[v[1]];
            mundo.teclado0 = v[2]; mundo.pas_interrupcion = v[3];
            for (int i = 0; i < 4; i++) mundo.nav[i] = v[4 + i];
            mundo.pantalla_siguiente = v[8]; mundo.check_objeto = v[9];
            mundo.dificultad = 2; mundo.semaforo = 2; mundo.fuera_mapa = 0;
            pon(&v[10]);
            protaUpdate();
            int r[15];
            lee(r);
            const int *e = &v[25];
            bool ok = mundo.semaforo == 0 && mundo.fuera_mapa == 0 && mundo.pantalla_siguiente == v[40]
                      && mundo.check_objeto == v[41];
            for (int i = 0; i < 15; i++) ok = ok && r[i] == e[i];
            pasos++; pasos_sec++;
            if (!ok)
            {
                if (malos < 8)
                {
                    printf("DISTINTO %s paso del fotograma %d (teclado %02X):\n", sec, frame, v[2]);
                    for (int i = 0; i < 15; i++)
                        printf("   %-8s antes %3d  original %3d  port %3d%s\n", NOMBRES[i], v[10 + i], e[i], r[i],
                               r[i] != e[i] ? "  <--" : "");
                    printf("   pantalla_sig %d/%d check_objeto %d/%d fuera_mapa %d\n", v[40], mundo.pantalla_siguiente,
                           v[41], mundo.check_objeto, mundo.fuera_mapa);
                }
                malos++; malos_sec++;
            }
        }
    }
    fclose(f);
    if (sec[0]) printf("  %-24s %4d pasos, %d distintos\n", sec, pasos_sec, malos_sec);
    printf("trazas: %d pasos, %d distintos del original\n", pasos, malos);
    if (malos) fails++;
    if (pasos == 0) { printf("no hay pasos en las trazas\n"); fails++; }

    if (fails) { printf("test_prota: %d fallos\n", fails); return 1; }
    printf("test_prota: OK\n");
    return 0;
}
