// Opciones del port (extra de la MD): estado, valores por defecto, bloque de SRAM en bytes, mando -> TECLADO0 del
// original, volumen (TL del YM2612) y zonas que se ofrecen al jugar. Sin SGDK: se compila igual en la ROM y en PC
// (md/tests/test_opciones.c, gcc -DHOST_TEST).
#pragma once
#ifdef HOST_TEST
#include <stdint.h>
#include <stdbool.h>
typedef int16_t s16; typedef uint16_t u16; typedef uint8_t u8; typedef int32_t s32; typedef uint32_t u32;
// Bits del mando con los mismos valores que SGDK (joy.h)
#define BUTTON_UP       0x0001
#define BUTTON_DOWN     0x0002
#define BUTTON_LEFT     0x0004
#define BUTTON_RIGHT    0x0008
#define BUTTON_B        0x0010
#define BUTTON_C        0x0020
#define BUTTON_A        0x0040
#define BUTTON_START    0x0080
#ifndef TRUE
#define TRUE    true
#define FALSE   false
#endif
#else
#include <genesis.h>
#endif

typedef struct
{
    u8 idioma;      // IDIOMA_ES / IDIOMA_EN
    u8 volMusica;   // 0-7 (7 = el nivel de siempre, 0 = mudo)
    u8 volFx;       // 0-7
    u8 botones;     // 0 = A corto + B largo, 1 = A largo + B corto
    u8 cruceta;     // 1 = arriba/abajo saltan (largo/corto, como el original)
    u8 colores;     // 0 = CPC tal cual, 1 = suavizados (75 % propio, 25 % gris)
    u8 modoMD;      // 1 = efectos de MD en el menu
    u8 zonas;       // Zonas_Liberadas: bit 0 selva, bit 1 hielo, bit 2 fuego
} Opciones;

enum { IDIOMA_ES, IDIOMA_EN, IDIOMA_NUM };
enum { ZONA_TEMPLO, ZONA_SELVA, ZONA_HIELO, ZONA_FUEGO };

extern Opciones opt;

void opDefecto(Opciones *o);

// Bloque de SRAM: 'PRF2', los 8 bytes de Opciones, complemento de la suma de los 12 anteriores, relleno a 0
#define OP_SRAM_BYTES   16
void opEscribe(const Opciones *o, u8 buf[OP_SRAM_BYTES]);
// FALSE = marca o suma mal o algun valor fuera de rango; entonces o queda con los valores por defecto
bool opLee(Opciones *o, const u8 buf[OP_SRAM_BYTES]);
// Bloque viejo PRF1 (modo del boton C): modo MD = colores suavizados y sin cruceta; modo CPC = colores CPC y cruceta
void opMigraPrf1(Opciones *o, u8 modoMD);

// Marca de «intro vista» en la SRAM (fuera del bloque PRF2: guardar las opciones no la borra): 'INTR'
#define INTRO_SRAM_BYTES    4
bool introVista(const u8 buf[INTRO_SRAM_BYTES]);
void introMarca(u8 buf[INTRO_SRAM_BYTES]);

// Marca de «final visto» (bytes 12-15, libres entre INTR y PRF2): 'FINL'
#define FINAL_SRAM_BYTES    4
bool finalVista(const u8 buf[FINAL_SRAM_BYTES]);
void finalMarca(u8 buf[FINAL_SRAM_BYTES]);

// Mando (bits BUTTON_*) -> TECLADO0: 1 << JOY_UP salto largo, 1 << JOY_DOWN salto corto, izquierda y derecha
u8 opTeclado(const Opciones *o, u16 pad);

// TL de un operador ya ajustado (MUSICA_MAS / fxMas) -> TL con el volumen: 127 se queda, vol 0 = 127 (mudo),
// si no, TL + (7 - vol) * 4 (unos 3 dB por paso) sin pasar de 127
u8 tlVolumen(u8 tl, u8 vol);

// Zonas que se ofrecen al jugar (nuevo_menu): ninguna si no hay liberadas; si hay alguna, TEMPLO y SELVA, y HIELO
// (bit 1) y FUEGO (bit 2) si estan abiertas. Devuelve cuantas y las pone en lista (ZONA_*).
u8 zonasOfrecidas(u8 zonas, u8 lista[4]);
