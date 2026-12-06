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

static int animN, seN, bckN, seSalas[4];
static u8 animId[4];
static void animStub(const Static *s) { if (animN < 4) animId[animN] = s->id; animN++; }
static void seStub(u8 n) { if (seN < 4) seSalas[seN] = n; seN++; }
static void bckStub(void) { bckN++; }
static Static *buscaStatic(u8 id) { for (int i = 0; i < MAX_STATICS; i++) if (obj.st[i].id == id) return &obj.st[i]; return 0; }

static int indiceSala(int n)          // las pantallas con puzle al azar: la variante 1 (como objetos_esperado.txt)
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
    obj.variante = 1;
    int n, salas = 0, sinSala = 0;
    while (fscanf(f, " sala %d", &n) == 1)
    {
        unsigned dur[128], esp[ROOM_W * ROOM_H];
        for (int i = 0; i < 128; i++) if (fscanf(f, "%u", &dur[i]) != 1) return 1;
        for (int i = 0; i < ROOM_W * ROOM_H; i++) if (fscanf(f, "%u", &esp[i]) != 1) return 1;
        int r = indiceSala(n);
        if (r < 0) { sinSala++; continue; }       // 27-29, 34 y 38: pantallas aún sin exportar
        memcpy(mapa, room_maps[r], sizeof(mapa));
        objCargaSala((u8)n, room_durezas[r]);
        int md = 0, mm = 0;
        for (int i = 0; i < 128; i++) md += obj.durezas[i] != dur[i];
        for (int i = 0; i < ROOM_W * ROOM_H; i++) mm += mapa[i] != esp[i];
        CHECK(md == 0 && mm == 0, "pantalla %d: %d bytes de durezas y %d tiles distintos", n, md, mm);
        salas++;
    }
    fclose(f);
    CHECK(salas == 49 && sinSala == 5, "%d pantallas comprobadas y %d sin exportar", salas, sinSala);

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

    // 7. Tramas (Objeto_Trama_Trigger): la 5 de la pantalla 8 abre con la llave 2 la puerta 9 (STATIC1, misma pantalla)
    objAnimPuerta = animStub; objSalaSE = seStub; objBck = bckStub;
    objNuevaPartida();
    int r8 = indiceSala(8);
    memcpy(mapa, room_maps[r8], sizeof(mapa));
    objCargaSala(8, room_durezas[r8]);
    CHECK(animN == 0, "puerta cerrada: no sube al pintar la pantalla");
    Static *tr = buscaStatic(5);
    CHECK(tr != 0 && obj.st[1].id == 9, "pantalla 8: trama 5 y la puerta 9 en STATIC1");
    if (tr)
    {
        u8 tx = tr->x / 4, ty = tr->y;
        mundo.check_objeto = BIT_OBJETO;
        objTocaObjeto(tx, ty, 4, 16);
        CHECK(obj.estado[5] == 1 && obj.estado[9] == 1 && animN == 0, "sin la llave 2 no pasa nada");
        obj.estado[2] = 0;
        obj.marcador[0] = 0; obj.marcador[1] = (u8)(tr->stile + 1);
        mundo.check_objeto = BIT_OBJETO;
        mundo.fx = 0;
        objTocaObjeto(tx, ty, 4, 16);
        CHECK(obj.estado[9] == 0 && obj.estado[5] == 0, "con la llave: puerta 9 y trama 5 a 0");
        CHECK(animN == 1 && animId[0] == 9 && seN == 0 && bckN == 1, "Scroll_Puerta de STATIC1 y Bck_Sprite0 (%d %d %d)",
              animN, seN, bckN);
        CHECK(obj.marcador[1] == 0 && marc[1][17] == stile_md[stile_off[STILE_FP]], "la llave sale del hueco 1");
        CHECK(mundo.fx == 6, "SND_COGER");
        memcpy(mapa, room_maps[r8], sizeof(mapa));     // repintar la pantalla 8 con la puerta abierta: vuelve a subir
        objCargaSala(8, room_durezas[r8]);
        CHECK(animN == 2 && animId[1] == 9, "puerta abierta: sube otra vez al pintar la pantalla");
    }

    // 8. Trama 3 de la pantalla 4 (llave 0): la puerta 1 está en la pantalla 2 -> Pinta_Pantalla_SE(2) y luego (4)
    animN = seN = bckN = 0;
    objNuevaPartida();
    int r4 = indiceSala(4);
    memcpy(mapa, room_maps[r4], sizeof(mapa));
    objCargaSala(4, room_durezas[r4]);
    tr = buscaStatic(3);
    CHECK(tr != 0, "pantalla 4: trama 3");
    if (tr)
    {
        obj.estado[0] = 0;
        mundo.check_objeto = BIT_OBJETO;
        objTocaObjeto(tr->x / 4, tr->y, 4, 16);
        CHECK(seN == 2 && seSalas[0] == 2 && seSalas[1] == 4 && animN == 0 && bckN == 1,
              "Pinta_Pantalla_SE de la 2 y luego de la 4 (%d: %d %d)", seN, seSalas[0], seSalas[1]);
        CHECK(obj.estado[1] == 0 && obj.estado[3] == 0, "puerta 1 y trama 3 a 0");
        objPintaSala(2);
        CHECK(animN == 1 && animId[0] == 1, "la pantalla 2 pintada con la puerta 1 abierta la sube");
    }
    objAnimPuerta = 0; objSalaSE = 0; objBck = 0;

    // 9. Un paso de Scroll_Puerta: las líneas 0..d-1 suben una y la d queda vacía
    u32 b[8];
    for (int i = 0; i < 8; i++) b[i] = (u32)(i + 1);
    objScrollPaso(b, 2, 2);
    CHECK(b[0] == 3 && b[1] == 4 && b[2] == 5 && b[3] == 6 && b[4] == 0 && b[5] == 0 && b[6] == 7 && b[7] == 8,
          "objScrollPaso(d = 2)");

    // 5. Puzle de la pantalla 13 (variante 1: piezas 15, 14, 16, 17): la mala no se borra y avisa; las buenas avanzan el
    //    color; la cuarta abre la puerta y pasa a la pantalla 14
    objNuevaPartida();
    obj.variante = 1;
    int r13b = indiceSala(13);
    memcpy(mapa, room_maps[r13b], sizeof(mapa));
    objCargaSala(13, room_durezas[r13b]);
    objAnimPuerta = animStub; animN = 0;
    prota.checks = 1 << CHECK_PATH;
    mundo.pantalla_siguiente = 0;
    static const u8 orden[4] = {15, 14, 16, 17};
    static const u8 px[4] = {88 / 4, 104 / 4, 120 / 4, 136 / 4};   // id 14..17
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(px[2], 28, 4, 16);                                // id 16 en la etapa 0: mala
    CHECK(obj.estado[16] == 1 && obj.puzzle13 == 0 && !(prota.checks & (1 << CHECK_CAMBIO)), "pieza mala: sigue y no avanza");
    for (int e = 0; e < 4; e++)
    {
        mundo.check_objeto = BIT_OBJETO; mundo.fx = 0;
        objTocaObjeto(px[orden[e] - 14], 28, 4, 16);
        CHECK(obj.estado[orden[e]] == 0, "pieza %d borrada en la etapa %d", orden[e], e);
        if (e < 3) CHECK(obj.puzzle13 == e + 1 && mundo.fx == 7, "etapa %d: avanza el color y suena", e);
    }
    CHECK(mundo.pantalla_siguiente == 14 && (prota.checks & (1 << CHECK_CAMBIO)) && !(prota.checks & (1 << CHECK_PATH)),
          "cuarta pieza: pasa a la pantalla 14");
    CHECK(prota.x == 0x3A && prota.y == 8 && obj.zonas_liberadas == 1 && animN == 1, "posicion de entrada, zona liberada y puerta");

    // 9. Puzle de la pantalla 26 (variante 1: 1, 3, 2, 4): cada toque pasa la trama al supertile siguiente (30 cuadros de
    //    margen); el cierre mata si no coincide y, si coincide, abre la puerta y pasa a la pantalla 32
    objNuevaPartida();
    obj.variante = 1;
    int r26 = indiceSala(26);
    memcpy(mapa, room_maps[r26], sizeof(mapa));
    objCargaSala(26, room_durezas[r26]);
    CHECK(buscaStatic(36) && buscaStatic(39) && buscaStatic(40), "pantalla 26: tramas 36-39 y cierre 40");
    CHECK(obj.temp_puzzle2[0] == 1 && obj.temp_puzzle2[3] == 1, "temp_puzzle1x a 1 al empezar");
    animN = 0;
    mundo.pas_interrupcion = 100;
    mundo.check_objeto = BIT_OBJETO; mundo.fx = 0;
    objTocaObjeto(56 / 4, 56, 4, 16);
    CHECK(obj.temp_puzzle2[0] == 2 && mundo.fx == 7, "primer toque: 2 y suena");
    mundo.pas_interrupcion = 110;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(56 / 4, 56, 4, 16);
    CHECK(obj.temp_puzzle2[0] == 2, "a los 10 cuadros no cuenta");
    mundo.pas_interrupcion = 130;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(56 / 4, 56, 4, 16);
    CHECK(obj.temp_puzzle2[0] == 3, "a los 30 cuadros cuenta");
    for (int i = 0; i < 2; i++)
    {
        mundo.pas_interrupcion += 30;
        mundo.check_objeto = BIT_OBJETO;
        objTocaObjeto(56 / 4, 56, 4, 16);
    }
    CHECK(obj.temp_puzzle2[0] == 1, "tras el 4 vuelve al 1");
    // cierre (id 40 en x=192, y=40) con la combinacion mala
    prota.checks = 0;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(192 / 4, 40, 4, 16);
    CHECK((prota.checks & (1 << CHECK_MUERTE)) && obj.estado[40] == 1 && obj.marcador[0] == 0 && obj.temp_puzzle2[0] == 1,
          "combinacion mala: muere, el cierre sigue activo y no cambia nada mas");
    obj.temp_puzzle2[0] = 1; obj.temp_puzzle2[1] = 3; obj.temp_puzzle2[2] = 2; obj.temp_puzzle2[3] = 4;
    prota.checks = 0;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(192 / 4, 40, 4, 16);
    CHECK(!(prota.checks & (1 << CHECK_MUERTE)) && mundo.pantalla_siguiente == 32, "tras fallar, la combinacion buena abre");
    // combinacion buena desde cero
    objNuevaPartida();
    obj.variante = 1;
    memcpy(mapa, room_maps[r26], sizeof(mapa));
    objCargaSala(26, room_durezas[r26]);
    static const u8 sol[4] = {1, 3, 2, 4};
    for (int i = 0; i < 4; i++) obj.temp_puzzle2[i] = sol[i];
    animN = 0;
    prota.checks = 1 << CHECK_PATH;
    mundo.pantalla_siguiente = 0;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(192 / 4, 40, 4, 16);
    CHECK(!(prota.checks & (1 << CHECK_MUERTE)) && mundo.pantalla_siguiente == 32 && (prota.checks & (1 << CHECK_CAMBIO)) &&
          prota.x == 4 && prota.y == 0x58 && obj.zonas_liberadas == 3 && animN == 1, "combinacion buena: pantalla 32 y zonas 3");

    // 10. Puzle de la pantalla 39 (tramas 53-56 en x = 64, 88, 136, 160, y = 32; cierre 57 en (112, 24)): como el 2, con
    //     la solucion objeto_puzzle21 (variante 1), la puerta en (0, 8) y salto a la pantalla 46 en (0x1C, 0x58)
    objNuevaPartida();
    obj.variante = 1;
    int r39 = indiceSala(39);
    memcpy(mapa, room_maps[r39], sizeof(mapa));
    objCargaSala(39, room_durezas[r39]);
    CHECK(buscaStatic(53) && buscaStatic(56) && buscaStatic(57), "pantalla 39: tramas 53-56 y cierre 57");
    static const u8 x3[4] = {64, 88, 136, 160};
    mundo.pas_interrupcion = 100; mundo.fx = 0;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(x3[2] / 4, 32, 4, 16);
    CHECK(obj.temp_puzzle3[2] == 2 && obj.temp_puzzle2[2] == 1 && mundo.fx == 7, "tocar la trama 55: temp_puzzle23 = 2");
    obj.temp_puzzle3[0] = 4;
    mundo.pas_interrupcion = 140;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(x3[0] / 4, 32, 4, 16);
    CHECK(obj.temp_puzzle3[0] == 1, "tras el 4 vuelve al 1");
    for (int i = 0; i < 4; i++) obj.temp_puzzle3[i] = objeto_puzzle21[1][i];
    obj.temp_puzzle3[3] = (u8)(obj.temp_puzzle3[3] % 4 + 1);
    prota.checks = 0;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(112 / 4, 24, 4, 16);
    CHECK(prota.checks & (1 << CHECK_MUERTE), "combinacion mala: muere");
    obj.temp_puzzle3[3] = objeto_puzzle21[1][3];
    animN = 0; prota.checks = 1 << CHECK_PATH; mundo.pantalla_siguiente = 0;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(112 / 4, 24, 4, 16);
    CHECK(!(prota.checks & (1 << CHECK_MUERTE)) && mundo.pantalla_siguiente == 46 && prota.x == 0x1C && prota.y == 0x58 &&
          obj.zonas_liberadas == 7 && animN == 1, "combinacion buena: pantalla 46 y zonas 7");

    // 11. Final (pantalla 53, objeto 65 en (120, 96)): solo se pinta con la puerta final (63) abierta; tocarlo lo borra y
    //     marca el final
    objNuevaPartida();
    int r53 = indiceSala(53);
    memcpy(mapa, room_maps[r53], sizeof(mapa));
    pintados = 0;
    objCargaSala(53, room_durezas[r53]);
    int sin = pintados;
    obj.estado[63] = 0;
    memcpy(mapa, room_maps[r53], sizeof(mapa));
    pintados = 0;
    objCargaSala(53, room_durezas[r53]);
    CHECK(pintados > sin && buscaStatic(65), "objeto final: solo se pinta con la puerta 63 abierta (%d, %d)", sin, pintados);
    mundo.final = 0;
    mundo.check_objeto = BIT_OBJETO;
    objTocaObjeto(120 / 4, 96, 4, 16);
    CHECK(mundo.final == 1 && obj.estado[65] == 0, "tocar el objeto final: fin y objeto borrado");

    printf("test_objetos: %d de %d pruebas bien\n", pruebas - fallos, pruebas);
    return fallos != 0;
}
