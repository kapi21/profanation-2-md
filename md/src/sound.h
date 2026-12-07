#ifndef SOUND_H
#define SOUND_H
#include <genesis.h>
#include "sound_data.h"
#include "fxajuste.h"
// Música y efectos del original (Arkos Tracker 1 / AY) en FM (YM2612) + ruido en el PSG; datos de tools/export_md_sound.py.
typedef struct { u8 fbAlg; u8 op[4][6]; } FmPatch;      // por operador: DT|MUL, TL, RS|AR, AM|D1R, D2R, SL|RR
extern FxAjuste fxAjustes[FXA_NUM];       // ajustes de cada efecto (editor); soundInit los pone de fabrica
void soundInit(void);                    // PSG, YM2612 y la HInt que lleva el sonido a 50 Hz
void fxPlay(u8 snd);                     // encola el efecto SND_* del original (1-8); el YM solo se toca desde la HInt
void songPlay(const SongDef* sg);
void soundStop(void);
void soundVolume(u8 musica, u8 fx);       // 0-7 (opciones): 7 = nivel de siempre, 0 = mudo
#endif
