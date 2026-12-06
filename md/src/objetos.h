// Objetos de las pantallas (statics): port de H Statics.asm, comun_otro_statics y Pinta_Supertile*_HL / Asigna_Durezas
// (H Pantallas-Tiles.asm). Sin SGDK: se compila igual en la ROM y en PC (md/tests, gcc -DHOST_TEST).
//
// En el original cada pantalla trae hasta 5 objetos (STATIC0-4): ID, TIPO, X, Y, supertile, constructor, trigger y TAG.
// El constructor se ejecuta al pintar la pantalla; el trigger, al tocarlo el prota. TABLA_OBJETOS guarda si cada uno
// sigue ahí (1) o ya se cogió / abrió (0): se pone todo a 1 al empezar la partida y morir no lo cambia.
// Las durezas de la pantalla se copian a RAM (MAPA_DUREZAS) porque los objetos las cambian.
#pragma once
#ifdef HOST_TEST
#include <stdint.h>
#include <stdbool.h>
typedef int16_t s16; typedef uint16_t u16; typedef uint8_t u8; typedef int32_t s32; typedef uint32_t u32;
#else
#include <genesis.h>
#endif

#define NUMERO_OBJETOS      66          // H Constantes.asm
#define MAX_STATICS         5           // STATIC0-4
#define STA_PUERTA          1
#define STA_OBJETO          2
#define STA_LLAVE           3

// Constructores (S_CONS) y triggers (S_TRIGGER) que usa la zona 1
enum { CONS_NORMAL = 1, CONS_TRAMA, CONS_TRAMAPUZZLE, CONS_PUZZLE, CONS_PUERTA,
       CONS_NORMAL_AZAR, CONS_TRAMA_AZAR, CONS_T2, CONS_T3, CONS_FINAL };   // Objeto_Aleatorio_Cons / _T_Cons: supertile según la variante (zona 2)
enum { TRIG_NULO = 1, TRIG_NORMAL, TRIG_TRAMA, TRIG_TRAMAPUZZLE, TRIG_PUZZLE2, TRIG_CIERRA2, TRIG_PUZZLE3, TRIG_CIERRA3, TRIG_FINAL };

typedef struct
{
    u8 id, tipo, x, y;                  // X en coordenadas del original (0-255, 8 por tile), Y en líneas
    u8 stile;                           // supertile (índice en stile_cab / stile_off de statics_data)
    u8 espejo;                          // bit 15 del DW del supertile (puertas: Pinta_Supertile_HL_Rotado)
    u8 cons, trig, tag;
} StaticDef;

typedef StaticDef Static;               // STATIC0-4 (id 255 = vacío)

typedef struct
{
    u8 estado[NUMERO_OBJETOS];          // TABLA_OBJETOS
    Static st[MAX_STATICS];             // STATIC0-4
    u8 durezas[128];                    // MAPA_DUREZAS (formato del original, lo lee prota.c)
    u8 asigna_durezas;                  // CHECK_ASIGNA_DUREZAS (Pinta_Pantalla_SE lo pone a 0)
    u8 variante;                        // combinación del puzle al azar (0-3): la fija main.c
    u8 zonas_liberadas;                 // Zonas_Liberadas (bit 0: zona 2 abierta)
    u8 temp_puzzle2[4];                 // temp_puzzle11-14: supertile elegido en cada una de las 4 tramas del puzle 2 (1-4)
    u8 temp_puzzle3[4];                 // temp_puzzle21-24: lo mismo para las tramas del puzle 3 (pantalla 39)
    u8 anterior_toque;                  // Anterior_toque: Pas_Interrupcion del último toque de una trama del puzle 2
    u8 puzzle13;                        // dstile_puzzle13 - STILE_85 (color del indicador del puzle 13, 0-3)
    u8 pantalla;                        // PANTALLA_ACTUAL (Statics_collide tiene excepciones en la 13 y la 26)
    u8 marcador[2];                     // CHECK_MARCADOR0/1: supertile + 1 del objeto en cada hueco (0 = vacío)
} Objetos;

extern Objetos obj;

// Dibujo (lo pone main.c; en las pruebas, un registro): tile de la zona de juego en (col, fila) de tiles, con el
// valor como room_maps (índice en room_tiles | 0x800 = espejo; 0 = fondo).
typedef void (*ObjPintaTile)(u8 col, u8 fila, u16 tile);
extern ObjPintaTile objPintaTile;
// Lo mismo en el marcador (con sus tintas): (col, fila) de tiles del marcador
extern ObjPintaTile objPintaMarcador;

// Lo que el original hace en pantalla y que pone main.c (en las pruebas, un registro):
//   objAnimPuerta: Scroll_Puerta sin las durezas (fundido de entrada si está en negro, sonido, la puerta sube línea a
//                  línea con el terremoto). Lo llama objetos.c y después quita las durezas.
//   objSalaSE:     Pinta_Pantalla_SE (fundido de salida, pantalla n sin enemigos ni durezas, sus objetos con
//                  objPintaSala y fundido de entrada). Se usa para enseñar la puerta que se abre en otra pantalla.
//   objBck:        Bck_Sprite0 (la posición de reaparición del prota pasa a ser la actual).
typedef void (*ObjStaticFn)(const Static *s);
typedef void (*ObjSalaFn)(u8 n);
typedef void (*ObjFn)(void);
extern ObjStaticFn objAnimPuerta;
extern ObjSalaFn objSalaSE;
extern ObjFn objBck;
extern ObjFn objMuerePuzzle;   // muere_por_puzzle: activa los enemigos SPRITE2, 3 y 5

// Al empezar la partida: TABLA_OBJETOS a 1 (H Ppal.asm) y el indicador del puzle 13 en STILE_85
// (Inicializa_tramas_aleatorias).
void objNuevaPartida(void);

// Pinta_Pantalla desde fin_stiles_pp: durezas de la pantalla a RAM y objetos de la pantalla n (número del original)
// con sus constructores. Los supertiles de la pantalla ya están pintados.
void objCargaSala(u8 n, const u8 *durezas);

// Pinta_Pantalla_SE desde los supertiles: CHECK_ASIGNA_DUREZAS a 0 (se queda así hasta la próxima objCargaSala, como en
// el original) y los objetos de la pantalla n con sus constructores. No cambia las durezas ni PANTALLA_ACTUAL.
void objPintaSala(u8 n);

// Un paso de Scroll_Puerta sobre un bloque de píxeles (filas de `palabras` u32 de 8 píxeles, `lineas` filas): las
// líneas 0..d-1 pasan a ser la siguiente (la puerta sube) y la línea d queda de fondo (0).
void objScrollPaso(u32 *buf, u8 palabras, u8 d);

// Pinta_Supertile_HL (objeto = 0), Pinta_Supertile_HL_Objeto (objeto = 1, dureza BIT_OBJETO) y
// Pinta_Supertile_HL_Rotado (espejo = 1)
void objPintaStile(u8 k, u8 x, u8 y, u8 espejo, u8 objeto);

// Prota_Toca_Objeto (H Prota.asm), una vez por cuadro después de protaUpdate: si el prota tocó una dureza de objeto
// (mundo.check_objeto), busca con Statics_collide el objeto que toca (STATIC0-4) y ejecuta su trigger.
// (x, y, ancho, alto) del prota como SPRITE0: X en bytes, ancho en bytes, Y y alto en líneas.
void objTocaObjeto(u8 x, u8 y, u8 ancho, u8 alto);

// Statics_collide: true si el rectángulo del prota toca el objeto (que debe seguir ahí, estado 1)
bool objColisiona(const Static *s, u8 x, u8 y, u8 ancho, u8 alto);

// Asigna_Durezas: dureza del tile del original `tile` en (y, x); objeto = BIT_OBJETO
void objAsignaDureza(u8 y, u8 x, u8 tile, u8 objeto);
