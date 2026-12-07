// Ajustes de los efectos (editor de la ROM): tono, duracion, volumen, ruido y timbre de cada uno. Los datos de los
// efectos no cambian: sound.c los aplica al reproducir. Sin SGDK: se compila igual en la ROM y en PC
// (md/tests/test_fxajuste.c, gcc -DHOST_TEST).
#pragma once
#ifdef HOST_TEST
#include <stdint.h>
#include <stdbool.h>
typedef int8_t s8; typedef uint8_t u8; typedef int16_t s16; typedef uint16_t u16; typedef uint32_t u32;
#ifndef TRUE
#define TRUE    true
#define FALSE   false
#endif
#else
#include <genesis.h>
#endif

#define FXA_NUM         8       // los efectos del original (NUM_FX de sound_data.h)
#define FXA_PSG         255     // timbre de los que van al tono del PSG (FX_PSG): no se cambia
#define FXA_TIMBRES     7
#define FXA_TONO_MAX    12      // semitonos, arriba y abajo
#define FXA_DUR_MIN     50      // duracion en %
#define FXA_DUR_MAX     200
#define FXA_DUR_PASO    25

typedef struct { s8 tono; u8 dur, vol, ruido, timbre; } FxAjuste;

void fxaDefecto(FxAjuste *a, u8 efecto, u8 patch);      // el efecto (0-7) como suena de fabrica (patch = fxPatch[efecto])
u16 fxaFm(u16 fr, s8 tono);                             // frecuencia FM (bloque << 11 | F-number) transportada
u16 fxaPsg(u16 n, s8 tono);                             // periodo del PSG (1-1023) transportado
u16 fxaCuadros(u16 frames, u8 dur);                     // fotogramas que dura con esa duracion
u16 fxaFuente(u16 t, u8 dur, u16 frames);               // fotograma de los datos que toca en el instante t

// Bloque de SRAM: 'SFX1', 5 bytes por efecto, complemento de la suma de los anteriores, relleno a 0
#define FXA_SRAM_BYTES  48
void fxaEscribe(const FxAjuste a[FXA_NUM], u8 buf[FXA_SRAM_BYTES]);
// FALSE = marca, suma o valor mal; entonces todos quedan de fabrica
bool fxaLee(FxAjuste a[FXA_NUM], const u8 buf[FXA_SRAM_BYTES], const u8 patch[FXA_NUM]);

#ifndef HOST_TEST
void fxaCarga(void);            // SRAM -> fxAjustes (main.c)
void fxaGuarda(void);           // fxAjustes -> SRAM
#endif
