// Pruebas en PC de md/src/objetos.c. Necesita md/src/room_data.c, statics_data.c y ref/out/objetos_esperado.txt
// (tools/export_md_room.py): durezas y mapa de cada pantalla de la zona 1 con sus objetos, sacados del port de Python
// (tools/profa_pantallas.py), que tools/check_pantallas.py --objetos comprueba contra el original.
#include <stdio.h>
#include <string.h>
#include "objetos.h"
#include "statics_data.h"
#include "room_data.h"
#include "prota.h"

static int fallos, pruebas;
#define CHECK(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLO: " __VA_ARGS__); printf("\n"); } } while (0)

static u16 mapa[ROOM_W * ROOM_H];
static int pintados;

static void pinta(u8 col, u8 fila, u16 tile)
{
    if (col < ROOM_W && fila < ROOM_H) mapa[fila * ROOM_W + col] = tile;
    pintados++;
}

static u16 marc[8][32];
static int marcPintados;

static void pintaMarc(u8 col, u8 fila, u16 tile)
{
    if (col < 32 && fila < 8) marc[fila][col] = tile;
    marcPintados++;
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

    // 4. Coger la llave 2 de la pantalla 3 (x=208, y=8; supertile de 2x2): Objeto_Normal_Trigger
    objPintaMarcador = pintaMarc;
    objNuevaPartida();
    CHECK(marcPintados == 8, "al empezar se pintan los dos huecos del marcador (%d tiles)", marcPintados);
    CHECK(marc[1][14] == stile_md[stile_off[STILE_FP]] && marc[2][18] == stile_md[stile_off[STILE_FP] + 3],
          "huecos vacios con dstile_fp");
    int r3 = indiceSala(3);
    memcpy(mapa, room_maps[r3], sizeof(mapa));
    objCargaSala(3, room_durezas[r3]);
    u8 kLlave = obj.st[0].stile;
    mundo.check_objeto = 0;
    objTocaObjeto(50, 0, 4, 16);
    CHECK(obj.estado[2] == 1, "sin CHECK_OBJETO no se coge");
    mundo.check_objeto = BIT_OBJETO;
    mundo.fx = 0;
    objTocaObjeto(50, 0, 4, 16);
    CHECK(mundo.check_objeto == 0, "CHECK_OBJETO se limpia");
    CHECK(obj.estado[2] == 0 && obj.st[0].id == 255, "llave 2 cogida y STATIC0 libre");
    CHECK(mapa[1 * ROOM_W + 26] == 0 && mapa[2 * ROOM_W + 27] == 0, "llave borrada de la pantalla");
    CHECK(memcmp(obj.durezas, room_durezas[r3], 128) == 0, "sin durezas de objeto (la pantalla 3 queda como sin la llave)");
    CHECK(obj.marcador[0] == kLlave + 1 && obj.marcador[1] == 0, "llave en el hueco 0 del marcador");
    CHECK(marc[1][14] == stile_md[stile_off[kLlave]] && marc[2][15] == stile_md[stile_off[kLlave] + 3],
          "llave pintada en el marcador (fila 1, columna 14)");
    CHECK(mundo.fx == 6, "SND_COGER");

    // 5. La segunda va al hueco 1; la tercera lo pisa (Imprimo_Objeto_Marcador solo mira el hueco 0)
    Static falsa = {4, STA_LLAVE, 100, 40, 3, 0, CONS_NORMAL, TRIG_NORMAL, 0};
    obj.st[0] = falsa;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(100 / 4, 40, 4, 16);
    CHECK(obj.marcador[0] == kLlave + 1 && obj.marcador[1] == 4, "segunda en el hueco 1");
    falsa.id = 8; falsa.stile = 5;
    obj.st[0] = falsa;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(100 / 4, 40, 4, 16);
    CHECK(obj.marcador[0] == kLlave + 1 && obj.marcador[1] == 6, "tercera pisa el hueco 1");

    // 6. Statics_collide: bordes (8 bits) y las excepciones de las pantallas 13 y 26
    Static o = {20, STA_LLAVE, 100, 40, 0, 0, CONS_NORMAL, TRIG_NORMAL, 0};
    obj.estado[20] = 1;
    obj.pantalla = 1;
    CHECK(objColisiona(&o, 24, 40, 4, 16), "prota en x=96..112 toca el objeto en 100");
    CHECK(!objColisiona(&o, 20, 40, 4, 16), "aRight = 96 <= bLeft = 99");
    CHECK(objColisiona(&o, 21, 40, 4, 16), "aRight = 100 > bLeft = 99");
    CHECK(!objColisiona(&o, 30, 40, 4, 16), "aLeft = 120 >= bRight = 117");
    CHECK(objColisiona(&o, 29, 40, 4, 16), "aLeft = 116 < bRight = 117");
    obj.pantalla = 13;
    CHECK(!objColisiona(&o, 29, 40, 4, 16), "pantalla 13: bRight = 116, aLeft = 116 no toca");
    obj.pantalla = 1;
    CHECK(objColisiona(&o, 24, 56, 4, 16), "y = 56 < bTop = 57");
    CHECK(!objColisiona(&o, 24, 57, 4, 16), "y = 57 = bTop");
    obj.pantalla = 26;
    CHECK(!objColisiona(&o, 24, 49, 4, 16), "pantalla 26: bTop = 49");
    obj.pantalla = 1;
    CHECK(!objColisiona(&o, 24, 23, 4, 16), "aTop = 39 = bBottom");
    CHECK(objColisiona(&o, 24, 24, 4, 16), "aTop = 40 > bBottom = 39");
    obj.estado[20] = 0;
    CHECK(!objColisiona(&o, 24, 40, 4, 16), "objeto ya cogido: no toca");

    printf("test_objetos: %d de %d pruebas bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
