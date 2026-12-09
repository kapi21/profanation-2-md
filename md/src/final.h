// Guion del final (Final_Trigger, H Statics.asm) y del OUTTRO (H Intro.asm), paso a paso a 50 Hz. Sin SGDK: se
// compila igual en la ROM y en PC (md/tests/test_final.c). Lo pinta final_md.c.
//
// Tiempos: terremoto = 80 (igual que la intro, medido). Espera_Ending B=100 y scroll STEC derivados de esa
// calibracion (espera_mucho ~1,6 cuadros; espera_mucho_80+wVb1 ~6). Si en consola se nota distinto, retocar aqui.
#pragma once
#include "opciones.h"

enum
{
    FINAL_TERR1,
    FINAL_END1,         // Scroll_Ending Texto_End1
    FINAL_TERR2,
    FINAL_PHANTIS,      // Pinta_Camelot_Phantis + Espera_Ending
    FINAL_END2,         // Imprime_Texto End2 + espera
    FINAL_END21,
    FINAL_END5,         // Scroll_Ending End5
    FINAL_TERR3,
    FINAL_CAMELOT,
    FINAL_END6,         // End6 en BC #0818
    FINAL_TERR4,
    FINAL_SALA55,       // Pinta_Pantalla_SE(55) + espera
    FINAL_END7,
    FINAL_END8,         // GAME OVER + fadein; luego espera tecla
    FINAL_TECLA,
    FINAL_FIN
};

#define FINAL_EV_PASO    1
#define FINAL_EV_LETRA   2
#define FINAL_EV_SALIR   8      // Start en la repeticion («ver final»)

typedef struct
{
    u8 paso;
    bool repetida;
    u16 t;
    u16 letra;
} Final;

void finalIni(Final *f, bool repetida);
// largo: del scroll en curso; a/start: flancos; tecla: cualquier boton (TECLADO0|1) en FINAL_TECLA
u8 finalPaso(Final *f, u16 largo, bool a, bool start, bool tecla);

bool finalTiembla(const Final *f);
u8 finalSala(u8 paso);              // 0 = no cambia (sigue la del templo); 55 = sala del final
u8 finalSprite(u8 paso);            // 0 = ninguno; 1 = PHANTIS; 2 = CAMELOT
bool finalFunde(u8 paso);           // fundido al entrar en el paso
bool finalScroll(u8 paso);          // el texto del paso va en scroll
u8 finalTextoId(u8 paso);           // id de textos.h (TX_END*); 255 = sin texto propio
u8 finalTextoX(u8 paso);            // columna de tiles (0 o 3 = #18/8)
u8 finalTextoY(u8 paso);            // fila relativa a ROOM_Y (0 o 1)

/* OUTTRO (sin vidas / ESC): scroll «eres muy malo» + GAME OVER */
enum { OUTTRO_SCROLL, OUTTRO_GAMEOVER, OUTTRO_ESPERA, OUTTRO_FIN };

#define OUTTRO_EV_PASO   1
#define OUTTRO_EV_LETRA  2

typedef struct { u8 paso; u16 t; u16 letra; } Outtro;

void outtroIni(Outtro *o);
u8 outtroPaso(Outtro *o, u16 largo);        // un paso a 50 Hz; largo del Texto_Outtro
