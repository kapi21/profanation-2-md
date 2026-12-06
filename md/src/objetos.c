// Objetos de las pantallas (statics). Ver objetos.h.
#include "objetos.h"
#include "statics_data.h"
#include "prota.h"                      // BIT_*

#define DUREZAS_TOTAL       136         // H Constantes.asm: tiles < 136 son pared, < 143 matan, el resto vacío
#define DUREZAS_MATAN       143
#define ANCHO_MAPA_PX       256
#define ALTO_MAPA_PX_OBJ    128
#define SND_COGER           6           // Toca_FX al coger un objeto

Objetos obj;
ObjPintaTile objPintaTile;
ObjPintaTile objPintaMarcador;
ObjStaticFn objAnimPuerta;
ObjSalaFn objSalaSE;
ObjFn objBck;
ObjFn objMuerePuzzle;
#define SND_SELECCION       7           // Toca_FX al acertar una pieza del puzle 13

#define MARCADOR_COL0      14          // Imprimo_Objeto_Marcador: huecos en (fila 1, columnas 14 y 17)
#define MARCADOR_COL1      17
#define MARCADOR_FILA      1

// Pinta_Supertile_Marcador_HL en (fila 1, col): los tiles del supertile de izquierda a derecha y de arriba abajo
static void pintaMarcador(u8 k, u8 col)
{
    u8 cab = stile_cab[k];
    const u16 *md = &stile_md[stile_off[k]];
    if (!objPintaMarcador) return;
    for (u8 f = 0; f < (cab & 15); f++)
        for (u8 i = 0; i < ((cab >> 4) & 7); i++)
            objPintaMarcador((u8)(col + i), (u8)(MARCADOR_FILA + f), *md++);
}

void objNuevaPartida(void)
{
    for (u8 i = 0; i < NUMERO_OBJETOS; i++) obj.estado[i] = 1;
    obj.puzzle13 = 0;
    for (u8 i = 0; i < 4; i++) obj.temp_puzzle2[i] = 1;      // Inicializa_tramas_aleatorias
    for (u8 i = 0; i < 4; i++) obj.temp_puzzle3[i] = 1;
    obj.anterior_toque = 0;
    mundo.final = 0;
    obj.zonas_liberadas = 0;
    obj.marcador[0] = obj.marcador[1] = 0;    // H Ppal.asm: CHECK_MARCADOR0/1 a 0 y los dos huecos con dstile_fp
    pintaMarcador(STILE_FP, MARCADOR_COL0);
    pintaMarcador(STILE_FP, MARCADOR_COL1);
}

// Asigna_Durezas (H Pantallas-Tiles.asm). El par de bits sale con SRL E / RLA dos veces: las columnas 1 y 2 de cada
// grupo de 4 quedan cambiadas (Lee_Durezas lee igual, ver protaLeeDurezas).
void objAsignaDureza(u8 y, u8 x, u8 tile, u8 objeto)
{
    u8 col = x >> 3;
    u16 off = (u16)y + (col >> 2);
    u8 par = (u8)(((col & 1) << 1) | ((col >> 1) & 1));
    u8 b;
    if (tile < DUREZAS_TOTAL) b = BIT_TOTAL;
    else if (tile < DUREZAS_MATAN) b = BIT_MATAN;
    else b = 0;
    if (objeto) b = BIT_OBJETO;
    if (off >= 128) return;             // el original escribiría detrás de MAPA_DUREZAS (no pasa en estas pantallas)
    u8 sh = (u8)(6 - 2 * par);
    obj.durezas[off] = (u8)((obj.durezas[off] & ~(3 << sh)) | (b << sh));
}

// Pinta_Supertile1_HL / Pinta_Supertile1_HL_Rotado: tiles de izquierda a derecha (en espejo, de derecha a izquierda
// empezando en x + (ancho-1)*8). Una columna que se sale por la derecha pasa a X = 255: no se pinta, pero su dureza se
// asigna (en la columna 31). Se para al pasar de la línea 128.
void objPintaStile(u8 k, u8 x, u8 y, u8 espejo, u8 objeto)
{
    u8 cab = stile_cab[k];
    u8 ancho = (cab >> 4) & 7, alto = cab & 15;
    const u16 *md = &stile_md[stile_off[k]];
    const u8 *orig = &stile_orig[stile_off[k]];
    if (espejo) x = (u8)(x + (ancho - 1) * 8);
    for (u8 f = 0; f < alto; f++)
    {
        u8 c = x;
        for (u8 i = 0; i < ancho; i++)
        {
            if (obj.asigna_durezas) objAsignaDureza(y, c, *orig, objeto);
            if (c != 255 && objPintaTile) objPintaTile(c >> 3, y >> 3, (u16)(*md | (espejo ? 0x800 : 0)));
            if (espejo) c = (c == 0) ? 255 : (u8)(c - 8);
            else c = (c >= ANCHO_MAPA_PX - 8) ? 255 : (u8)(c + 8);
            md++; orig++;
        }
        y += 8;
        if (y >= ALTO_MAPA_PX_OBJ) break;
    }
}

static void quitaDurezas(const Static *s);

// Scroll_Puerta: la 63 anula la 64, que no lleva scroll. La animación la hace main.c; al final, Quitar_Durezas_Static.
static void scrollPuerta(const Static *s)
{
    if (s->id == 63) obj.estado[64] = 0;
    if (s->id == 64) return;
    if (objAnimPuerta) objAnimPuerta(s);
    quitaDurezas(s);
}

void objScrollPaso(u32 *buf, u8 palabras, u8 d)
{
    for (u16 i = 0; i < (u16)d * palabras; i++) buf[i] = buf[i + palabras];
    for (u8 i = 0; i < palabras; i++) buf[(u16)d * palabras + i] = 0;
}

// Objeto_T2_Superior: el supertile que toca (temp_puzzle1x) 32 líneas por encima de la trama, con su sonido
static void puzzle2Superior(const Static *s)
{
    objPintaStile(stile_puzzle2[obj.temp_puzzle2[s->id - 36] - 1], s->x, (u8)(s->y - 32), 0, 0);
    mundo.fx = SND_SELECCION;
}

// Objeto_T3_Superior: como el del puzle 2, con tabla_puzzle3, temp_puzzle21-24 y 16 líneas por encima de la trama
static void puzzle3Superior(const Static *s)
{
    objPintaStile(stile_puzzle3[obj.temp_puzzle3[s->id - 53] - 1], s->x, (u8)(s->y - 16), 0, 0);
    mundo.fx = SND_SELECCION;
}

// Ejecuta_Constructores_Statics
static void constructor(const Static *s)
{
    switch (s->cons)
    {
    case CONS_NORMAL:                   // Objeto_Normal_Cons: solo si sigue ahí
    case CONS_TRAMAPUZZLE:              // Objeto_TramaPuzzle_Cons: igual
        if (obj.estado[s->id]) objPintaStile(s->stile, s->x, s->y, 0, 1);
        break;
    case CONS_TRAMA:                    // Objeto_Trama_Cons / Objeto_TT_Cons: siempre
        objPintaStile(s->stile, s->x, s->y, 0, 1);
        break;
    case CONS_T2:                       // Objeto_T2_Cons: la trama y, 32 líneas más arriba, el supertile elegido
        objPintaStile(s->stile, s->x, s->y, 0, 1);
        puzzle2Superior(s);
        break;
    case CONS_FINAL:                    // Final_Cons: como Objeto_TT_Cons, pero solo con la puerta final (63) abierta
        if (!obj.estado[63]) objPintaStile(s->stile, s->x, s->y, 0, 1);
        break;
    case CONS_T3:                       // Objeto_T3_Cons: igual, 16 líneas más arriba
        objPintaStile(s->stile, s->x, s->y, 0, 1);
        puzzle3Superior(s);
        break;
    case CONS_PUZZLE:                   // Objeto_Puzzle_Cons: el color actual del indicador (*dstilet_puzzle13)
        objPintaStile(stile_colores13[obj.puzzle13], s->x, s->y, 0, 1);
        break;
    case CONS_PUERTA:                   // Objeto_Puerta_Cons: dureza normal, en espejo si lleva el bit 15
        objPintaStile(s->stile, s->x, s->y, s->espejo, 0);
        if (!obj.estado[s->id]) scrollPuerta(s);    // abierta: vuelve a subir cada vez que se pinta la pantalla
        break;
    }
}

// comun_otro_statics de la pantalla n: STATIC0-4 y sus constructores
static void construye(u8 n)
{
    for (u8 i = 0; i < MAX_STATICS; i++) obj.st[i].id = 255;
    if (n >= 56) return;
    const StaticDef *d = &statics_def[statics_ini[n]];
    for (u8 i = 0; i < statics_num[n] && i < MAX_STATICS; i++)
    {
        obj.st[i] = d[i];               // comun_otro_statics
        if (d[i].cons == CONS_NORMAL_AZAR || d[i].cons == CONS_TRAMA_AZAR)      // Tramas_PuzzlesP2
        {
            obj.st[i].stile = stile_azar[d[i].id][obj.variante & 3];
            obj.st[i].cons = d[i].cons == CONS_NORMAL_AZAR ? CONS_NORMAL : CONS_TRAMA;
        }
        constructor(&obj.st[i]);
    }
}

void objCargaSala(u8 n, const u8 *durezas)
{
    for (u8 i = 0; i < 128; i++) obj.durezas[i] = durezas[i];
    obj.asigna_durezas = 1;
    obj.pantalla = n;
    construye(n);
}

void objPintaSala(u8 n)
{
    obj.asigna_durezas = 0;
    construye(n);
}

// Quitar_Durezas_Static: dureza vacía en el rectángulo del objeto, en pasos de 4 en X (cada columna dos veces). Las
// puertas toman el ancho de TAG.
static void quitaDurezas(const Static *s)
{
    u8 cab = stile_cab[s->stile];
    u8 ancho = (s->tipo == STA_PUERTA) ? s->tag : ((cab >> 4) & 7);
    u8 y = s->y;
    for (u8 f = 0; f < (cab & 15); f++)
    {
        u8 x = s->x;
        for (u8 i = 0; i < (u8)(2 * ancho); i++)
        {
            if (obj.asigna_durezas) objAsignaDureza(y, x, 0xFF, 0);
            x = (u8)(x + 4);
        }
        y = (u8)(y + 8);
    }
}

// Borro_Objeto: tiles de fondo (TILE_FONDO, el tile 0 de la MD) en el rectángulo del supertile, objeto desactivado,
// sin durezas y STATIC libre
static void borraObjeto(Static *s)
{
    u8 cab = stile_cab[s->stile];
    u8 y = s->y;
    for (u8 f = 0; f < (cab & 15); f++)
    {
        u8 x = s->x;
        for (u8 i = 0; i < ((cab >> 4) & 7); i++)
        {
            if (objPintaTile) objPintaTile(x >> 3, y >> 3, 0);
            x = (u8)(x + 8);
        }
        y = (u8)(y + 8);
    }
    obj.estado[s->id] = 0;
    quitaDurezas(s);
    s->id = 255;
}

// Borro_Objeto_Marcador: el hueco que tenga el supertile del objeto s (si no es el 0, el 1) queda vacío (dstile_fp)
static void borraMarcador(const Static *s)
{
    u8 h = (obj.marcador[0] == s->stile + 1) ? 0 : 1;
    obj.marcador[h] = 0;
    pintaMarcador(STILE_FP, h ? MARCADOR_COL1 : MARCADOR_COL0);
}

// Objeto_Trama_Trigger con TABLA_MOV_OBJETOS (trama, llave, puerta, salaA, salaB): si la llave ya está cogida, sale
// del marcador y la puerta se abre: en la misma pantalla (salaA = 0) con Scroll_Puerta de STATIC1 o STATIC2 (salaB),
// o enseñando la pantalla salaA (donde la puerta sube) y volviendo con salaB. Al final, la trama queda desactivada.
// Sin entrada en la tabla: teletransporte (objetos 34 y 35, TODO) o se coge como un objeto normal (fin_DOA).
static void borraObjeto(Static *s);
static void imprimeMarcador(const Static *s);

static void saltaPantalla(u8 n, u8 x, u8 y);

static void tramaTrigger(Static *s)
{
    for (u8 i = 0; i < NUM_MOV; i++)
    {
        const u8 *m = tabla_mov_objetos[i];
        if (m[0] != s->id) continue;
        if (obj.estado[m[1]]) return;               // la llave aún no está cogida
        borraMarcador(s);                           // Borro_Objeto_Marcador (con el supertile de la trama, IY)
        mundo.fx = SND_COGER;                       // Desactiva_Objeto_A_SND
        obj.estado[m[2]] = 0;
        if (m[3] == 0)
            scrollPuerta(&obj.st[m[4] == 1 ? 1 : 2]);    // misma_pantalla_OTT
        else if (objSalaSE)
        {
            objSalaSE(m[3]);
            objSalaSE(m[4]);
        }
        if (objBck) objBck();
        obj.estado[s->id] = 0;                      // IY: el STATIC de la trama, repintado igual por la salaB
        return;
    }
    if (s->id == 34 || s->id == 35)                 // TeleTransporteZona: no se borra; salta segun lo que quede por coger
    {
        mundo.fx = SND_SELECCION;
        if (obj.estado[18]) saltaPantalla(14, 0x3A, 0x08);
        else if (obj.estado[19]) saltaPantalla(15, 0x22, 0x18);
        else saltaPantalla(16, 0x22, 0x18);
        return;
    }
    Static copia = *s;                              // fin_DOA
    imprimeMarcador(&copia);
    borraObjeto(s);
}

// Imprimo_Objeto_Marcador: al hueco 0 si está vacío; si no, al 1 (aunque esté ocupado: lo pisa, como el original)
static void imprimeMarcador(const Static *s)
{
    u8 h = obj.marcador[0] ? 1 : 0;
    obj.marcador[h] = (u8)(s->stile + 1);
    pintaMarcador(s->stile, h ? MARCADOR_COL1 : MARCADOR_COL0);
}

// Statics_collide (H Colisiones.asm), con la aritmética de 8 bits del original. En la pantalla 13 el objeto no se
// ensancha un píxel a cada lado; en la 26 la parte de abajo no se alarga 8 líneas.
bool objColisiona(const Static *s, u8 x, u8 y, u8 ancho, u8 alto)
{
    if (s->id == 255 || !obj.estado[s->id]) return false;
    u8 aRight = (u8)(x * 4 + ancho * 4);
    u8 bLeft = (obj.pantalla == 13) ? s->x : (u8)(s->x - 1);
    if (bLeft >= aRight) return false;
    u8 bRight = (u8)(((obj.pantalla == 13) ? s->x : (u8)(s->x + 1)) + 16);
    if ((u8)(x * 4) >= bRight) return false;
    u8 aTop = (u8)(y + alto);
    if ((u8)(s->y - 1) >= aTop) return false;
    u8 bTop = (u8)(((obj.pantalla == 26) ? s->y : (u8)(s->y + 8)) + 9);
    return y < bTop;
}

// salta_pant_DOA: Abu pasa a la pantalla n en (x, y), sin camino de salto
static void saltaPantalla(u8 n, u8 x, u8 y)
{
    prota.x = x; prota.y = y;
    mundo.pantalla_siguiente = n;
    prota.checks &= (u8)~(1 << CHECK_PATH);
    prota.checks |= 1 << CHECK_CAMBIO;
}

// Objeto_TramaPuzzle_Trigger (puzzle_parte1): la pieza buena de la etapa se borra y el indicador pasa al color siguiente;
// la cuarta abre la puerta del fondo y pasa a la pantalla 14 (fin_puzzle13). La mala no se borra y activa los enemigos
// SPRITE2, 3 y 5 (muere_por_puzzle; su Toca_FX no suena nunca en el original, porque Z viene del JP NZ: no se reproduce).
static void puzzleTrigger(Static *s)
{
    if (s->id != objeto_puzzle1[obj.variante & 3][obj.puzzle13])
    {
        if (objMuerePuzzle) objMuerePuzzle();
        return;
    }
    borraObjeto(s);
    if (obj.puzzle13 < 3)
    {
        obj.puzzle13++;
        constructor(&obj.st[4]);                    // STATIC4: repinta el indicador
        mundo.fx = SND_SELECCION;
        return;
    }
    Static *p = &obj.st[0];                         // fin_puzzle13: STATIC0 pasa a ser la puerta (TAG 4)
    p->x = 224; p->y = 8; p->tipo = STA_PUERTA; p->stile = STILE_PUERTA13; p->tag = 4;
    scrollPuerta(p);
    saltaPantalla(14, 0x3A, 0x08);
    obj.zonas_liberadas |= 1;
}

// Objeto_Puzzle2_Trigger (puzzle_parte2): cada toque (con 30 cuadros de margen) pasa la trama al supertile siguiente
static void puzzle2Trigger(Static *s)
{
    if ((u8)(mundo.pas_interrupcion - obj.anterior_toque) < 30) return;
    obj.anterior_toque = mundo.pas_interrupcion;
    u8 *t = &obj.temp_puzzle2[s->id - 36];
    *t = (*t == 4) ? 1 : (u8)(*t + 1);
    puzzle2Superior(s);
}

// Objeto_Puzzle3_Trigger (puzzle_parte3): igual que el del puzle 2, con las tramas 53-56
static void puzzle3Trigger(Static *s)
{
    if ((u8)(mundo.pas_interrupcion - obj.anterior_toque) < 30) return;
    obj.anterior_toque = mundo.pas_interrupcion;
    u8 *t = &obj.temp_puzzle3[s->id - 53];
    *t = (*t == 4) ? 1 : (u8)(*t + 1);
    puzzle3Superior(s);
}

// Objeto_CierraPuzzle2_Trigger: si las cuatro tramas están como pide la combinación, la puerta sube y Abu pasa a la
// pantalla 32 con las zonas liberadas; si no, muere (muere_OCP2T). En el original, ese final hace además Borro_Objeto e
// Imprimo_Objeto_Marcador con IY = temp_puzzle11 (la tabla, no el objeto): borra casillas, desactiva un objeto de 1 a 4,
// pone un dibujo cualquiera en el marcador y deja temp_puzzle11 a 255. Es un fallo suyo y aquí no se reproduce: Abu
// muere y la combinación se queda como estaba.
static void cierraPuzzle2(Static *s)
{
    (void)s;
    for (u8 i = 0; i < 4; i++)
        if (obj.temp_puzzle2[i] != objeto_puzzle11[obj.variante & 3][i])
        {
            prota.checks |= 1 << CHECK_MUERTE;
            return;
        }
    Static *p = &obj.st[0];                         // STATIC0 pasa a ser la puerta (TAG 4)
    p->x = 224; p->y = 8; p->tipo = STA_PUERTA; p->stile = STILE_PUERTA26; p->tag = 4;
    scrollPuerta(p);
    saltaPantalla(32, 4, 0x58);
    obj.zonas_liberadas |= 3;
}

// Objeto_CierraPuzzle3_Trigger: igual que el del puzle 2; la puerta (1 de ancho) está en (0, 8) y Abu pasa a la
// pantalla 46 en (0x1C, 0x58) con las tres primeras zonas liberadas. Al fallar, el mismo fallo del original (no se copia).
static void cierraPuzzle3(Static *s)
{
    (void)s;
    for (u8 i = 0; i < 4; i++)
        if (obj.temp_puzzle3[i] != objeto_puzzle21[obj.variante & 3][i])
        {
            prota.checks |= 1 << CHECK_MUERTE;
            return;
        }
    Static *p = &obj.st[0];
    p->x = 0; p->y = 8; p->tipo = STA_PUERTA; p->stile = STILE_PUERTA26; p->tag = 1;
    scrollPuerta(p);
    saltaPantalla(46, 0x1C, 0x58);
    obj.zonas_liberadas |= 7;
}

// Ejecuta_Triggers_Statics
static void trigger(Static *s)
{
    switch (s->trig)
    {
    case TRIG_NORMAL:                   // Objeto_Normal_Trigger: se coge
    {
        Static copia = *s;              // Borro_Objeto deja el STATIC libre; el marcador usa sus datos (IY)
        borraObjeto(s);
        imprimeMarcador(&copia);
        mundo.fx = SND_COGER;
        break;
    }
    case TRIG_TRAMA:                    // Objeto_Trama_Trigger / Objeto_TT_Trigger
        tramaTrigger(s);
        break;
    case TRIG_TRAMAPUZZLE:              // puzle de la pantalla 13
        puzzleTrigger(s);
        break;
    case TRIG_PUZZLE2:                  // tramas del puzle 2 (pantalla 26)
        puzzle2Trigger(s);
        break;
    case TRIG_CIERRA2:
        cierraPuzzle2(s);
        break;
    case TRIG_PUZZLE3:                  // tramas del puzle 3 (pantalla 39)
        puzzle3Trigger(s);
        break;
    case TRIG_FINAL:                    // Final_Trigger: Borro_Objeto y el final (en la MD, de momento, un fin provisional)
        borraObjeto(s);
        mundo.final = 1;
        break;
    case TRIG_CIERRA3:
        cierraPuzzle3(s);
        break;
    default:                            // Objeto_Nulo_Trigger / Objeto_Puzzle_Trigger / Objeto_Puerta_Trigger
        break;
    }
}

void objTocaObjeto(u8 x, u8 y, u8 ancho, u8 alto)
{
    if (!mundo.check_objeto) return;
    mundo.check_objeto = 0;
    for (u8 i = 0; i < MAX_STATICS; i++)
        if (objColisiona(&obj.st[i], x, y, ancho, alto))
        {
            trigger(&obj.st[i]);
            return;
        }
}
