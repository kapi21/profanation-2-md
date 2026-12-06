// Enemigos (SPRITE1-6): port de Coge_Supersprites (H Pantallas-Tiles.asm), el reparto de las interrupciones
// (H Interrupciones.asm), rectangles_collide (H TecSoundOtros.asm) y las rutinas de cada tipo (H Malos.asm).
// Sin SGDK: se compila igual en la ROM y en PC (md/tests, gcc -DHOST_TEST).
//
// Ritmo del original (6 interrupciones por fotograma de 50 Hz):
//   myInt0: el prota.  myInt2: choque del prota con SPRITE1-6 (rectangles_collide).
//   myInt3/4/5: un enemigo cada una: SPRITE1-3 si Pas_Interrupcion es impar, SPRITE4-6 si es par. Al final de myInt5,
//   Pas_Interrupcion + 1. Cada enemigo se actualiza, pues, un fotograma de cada dos.
// Portados: la piedra que se deshace (Update_Piedra) y la patrulla (Update_Malo_Px y Update_Malo_Px_Wait: pájaro, hacha,
// bola, lápida, anillo, rayo, serpiente, momia, escorpión, cuca, araña y pirana) la gota (Update_Gota_*) los pinchos (Update_Pinchos*) y la flecha (Update_Flecha*). Los demás tipos se cargan con
// UPD_NADA (sin actualizar, dibujar ni chocar) hasta portarlos.
#pragma once
#ifdef HOST_TEST
#include <stdint.h>
#include <stdbool.h>
typedef int16_t s16; typedef uint16_t u16; typedef uint8_t u8; typedef int32_t s32; typedef uint32_t u32;
#else
#include <genesis.h>
#endif

#define NUMERO_MALOS        6           // SPRITE1-6 (NUMERO_SPRITES)
#define CHECK_ACTIVAR       5           // bits de _CHECKS de los enemigos (H Constantes.asm)
#define CHECK_MATA          6
#define CHECK_SIMETRIA      7
#define DERECHA_MALO        0           // _MIRADA: DERECHA 0, IZQUIERDA 1, ARRIBA 2, ABAJO 3
#define IZQUIERDA_MALO      1
#define ARRIBA_MALO         2
#define ABAJO_MALO          3

enum { UPD_NADA = 0, UPD_PIEDRA, UPD_PIEDRA_CAYENDO, UPD_PX, UPD_PXWAIT, UPD_GOTA_INI, UPD_GOTA, UPD_GOTA_FIN, UPD_PINCHOS_INI, UPD_PINCHOS,
       UPD_FLECHA_INI, UPD_FLECHA_INI1, UPD_FLECHA, UPD_FLECHA_FIN };   // la rutina _UPD (los ANIM_*, en malos_data.h)

typedef struct                          // un enemigo en los datos de la pantalla (6 bytes + cabecera de su TIPO_*)
{
    u8 y, x, idesp, icad;
    u8 ancho, alto, spr, mirada, checks;
    u8 upd;                             // rutina _UPD inicial (UPD_NADA = tipo sin portar)
    u8 anim;                            // animación inicial (_DSPR)
} MaloDef;

typedef struct                          // SPRITE1-6 (LONG_SPRITES = 22 bytes en el original)
{
    u8 id, ancho, alto, x, antx, y, anty;
    u8 anim;                            // _DSPR (animación de malos_data)
    u8 spr, spr_a;
    u8 upd;                             // _UPD (UPD_*)
    u8 mirada, idesp, desp, checks, adesp, icad, cad;
    u8 activo;                          // BIT_UPD de su SPRITEn_INT: se actualiza y choca
    u8 visible;                         // se ha pintado alguna vez (en el original se queda en pantalla aunque ya no
                                        // se actualice: la piedra al final de la caída)
} Malo;

extern Malo malos[NUMERO_MALOS];

// Coge_Supersprites de la pantalla n (número del original)
void malosCargaSala(u8 n);

// myInt2: choque del prota (X y ancho en bytes, Y y alto en líneas) con SPRITE1-6. Devuelve true si le mata (un
// enemigo con CHECK_MATA); a los que no matan les pone CHECK_ACTIVAR (salvo en la pantalla 13).
bool malosChoque(u8 pantalla, u8 x, u8 y, u8 ancho, u8 alto);

// myInt3-5: actualiza SPRITE1-3 o SPRITE4-6 según la paridad de Pas_Interrupcion (antes de sumarle 1)
void malosUpdate(u8 pas_interrupcion);
void malosUpdateInt(u8 nint, u8 pas_interrupcion);   // una sola de myInt3-5 (nint 0-2), para las pruebas

// Rutinas sueltas, para las pruebas
void malosUpdateUno(Malo *m);

// muere_por_puzzle: activa los enemigos SPRITE2, 3 y 5 (pieza mala del puzle de la pantalla 13)
void malosActivaPuzzle13(void);
u8 maloFrame(const Malo *m);            // fotograma del gráfico (malos_data) que toca pintar (mirando a la izquierda o no)
