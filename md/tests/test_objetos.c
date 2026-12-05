// Pruebas en PC de md/src/objetos.c. Necesita md/src/room_data.c, statics_data.c y ref/out/objetos_esperado.txt
// (tools/export_md_room.py): durezas y mapa de cada pantalla de la zona 1 con sus objetos, sacados del port de Python
// (tools/profa_pantallas.py), que tools/check_pantallas.py --objetos comprueba contra el original.
#include <stdio.h>
#include <string.h>
#include "objetos.h"
#include "statics_data.h"
#include "room_data.h"

static int fallos, pruebas;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO: " __VA_ARGS__); printf("\n"); } } while (0)

static u16 mapa[ROOM_W * ROOM_H];
static int pintados;

static void pinta(u8 col, u8 fila, u16 tile)
{
    if (col < ROOM_W && fila < ROOM_H) mapa[fila * ROOM_W + col] = tile;
    pintados++;
}

static int indiceSala(int n)            // las pantallas con puzle al azar: la variante 1 (como objetos_esperado.txt)
{
    for (int i = 0; i < ROOM_COUNT; i++)
        if (room_numbers[i] == n && (room_variante[i] == ROOM_SIN_VARIANTE || room_variante[i] == 1)) return i;
    return -1;
}

int main(void)
{
    objPintaTile = pinta;
    FILE *f = fopen("../../ref/out/objetos_esperado.txt", "r");
    if (!f) { printf("falta ref/out/objetos_esperado.txt (tools/export_md_room.py)\n"); return 1; }

    // 1. Cada pantalla de la zona 1 con todos los objetos (al empezar la partida): durezas y mapa como el port
    objNuevaPartida();
    int n, salas = 0;
    while (fscanf(f, " sala %d", &n) == 1)
    {
        unsigned dur[128], esp[ROOM_W * ROOM_H];
        for (int i = 0; i < 128; i++) if (fscanf(f, "%u", &dur[i]) != 1) return 1;
        for (int i = 0; i < ROOM_W * ROOM_H; i++) if (fscanf(f, "%u", &esp[i]) != 1) return 1;
        int r = indiceSala(n);
        CHECK(r >= 0, "pantalla %d no exportada", n);
        if (r < 0) continue;
        memcpy(mapa, room_maps[r], sizeof(mapa));
        objCargaSala((u8)n, room_durezas[r]);
        int md = 0, mm = 0;
        for (int i = 0; i < 128; i++) md += obj.durezas[i] != dur[i];
        for (int i = 0; i < ROOM_W * ROOM_H; i++) mm += mapa[i] != esp[i];
        CHECK(md == 0 && mm == 0, "pantalla %d: %d bytes de durezas y %d tiles distintos", n, md, mm);
        salas++;
    }
    fclose(f);
    CHECK(salas == 13, "%d pantallas en objetos_esperado.txt", salas);

    // 2. Una llave ya cogida (estado 0) no se pinta ni pone durezas: pantalla 1, llave 0
    int r1 = indiceSala(1);
    obj.estado[0] = 0;
    memcpy(mapa, room_maps[r1], sizeof(mapa));
    pintados = 0;
    objCargaSala(1, room_durezas[r1]);
    CHECK(pintados == 0, "llave cogida: %d tiles pintados", pintados);
    CHECK(memcmp(obj.durezas, room_durezas[r1], 128) == 0, "llave cogida: durezas cambiadas");
    CHECK(obj.st[0].id == 0 && obj.st[1].id == 255, "STATIC0 = llave 0, STATIC1 vacio");

    // 3. Indicador del puzle 13: el color sigue a dstile_puzzle13
    objNuevaPartida();
    obj.puzzle13 = 2;
    int r13 = indiceSala(13);
    memcpy(mapa, room_maps[r13], sizeof(mapa));
    objCargaSala(13, room_durezas[r13]);
    u8 k = stile_colores13[2];
    CHECK(mapa[(8 / 8) * ROOM_W + 112 / 8] == stile_md[stile_off[k]], "indicador del puzle 13 con el color 87");

    printf("test_objetos: %d de %d pruebas bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
