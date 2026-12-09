// Menús del port (extra de la MD, estilo OPA): presentación, título, elegir zona y opciones. Con SGDK.
// Ver docs/superpowers/specs/2026-12-06-menu-fase1-design.md.
#pragma once
#include <genesis.h>

// Ritmo: como la partida, 50 pasos por segundo. menuFrame espera un cuadro (vblank) y devuelve TRUE si toca paso
// (en NTSC, 5 de cada 6 cuadros); menuPaso espera hasta el siguiente paso.
bool menuFrame(void);
void menuPaso(void);

// Paletas del menú: menuPalSet pone la paleta n (PAL0-PAL3) de destino; se escribe en la CRAM con el brillo actual,
// justo después del vblank. menuFadeOut / menuFadeIn bajan / suben las 4 paletas en 8 pasos de 2 cuadros.
// menuFadeFx (si no es NULL) se llama en cada paso con el brillo 0-8 y con -1 al acabar (ondulación del MODO MD).
void menuPalSet(u8 n, const u16 *colores);
void menuNegro(void);                       // brillo 0 al momento (para preparar una pantalla a oscuras)
void menuFadeOut(void);
void menuFadeIn(void);
extern void (*menuFadeFx)(s8 k);

void menuEsperaSuelta(void);                // lo pulsado ahora no cuenta como pulsación hasta soltarlo (no bloquea)
u16 menuPulsado(void);                      // botones recién pulsados (flanco) desde la última llamada
void menuLimpia(void);                      // planos A y B vacíos, scroll a 0, sin sprites

// Texto con la tipografía del juego (textos.c) en un plano; lo que no está en la tipografía, en blanco
void textoPinta(VDPPlane plano, u8 col, u8 fila, const char *s, u16 pal);
u8 textoCentro(const char *s);              // columna para centrarlo en los 32 tiles

void splashShow(void);                      // KAP «presenta» / «un juego de» 4MHz / pantalla de carga con el MD; A/B/C pasa, START salta todas

// Paleta con la opción de colores: CPC tal cual o suavizada (75 % el color propio, 25 % gris). La usan partida y menús.
void palEstilo(u16 *dst, const u16 *src);

// Título: la sala 0 del original (con el logo, las dos gotas y los créditos desplazándose) y una lista con cursor en las
// filas del menú del original. Devuelve lo elegido.
enum { MENU_JUGAR, MENU_OPCIONES, MENU_INTRO, MENU_FINAL, MENU_SONIDO };
u8 tituloMenu(void);
extern bool devDesbloqueado;                // modo desarrollo desbloqueado con el codigo del titulo (codigo.c); dura hasta apagar
void pruebaSonido(void);                    // editor de efectos (easter egg / -DTEST_SONIDO); START vuelve
bool finalDesbloqueado(void);               // main.c: marca de «final visto» en la SRAM
void opcionesMenu(void);                    // pantalla de opciones (vuelve al título)
// Elegir zona (nuevo_menu): sala y posición de salida de la zona elegida; FALSE = B (vuelve al título)
bool zonaMenu(u8 *sala, u8 *x, u8 *y);

// La intro (intro_md.c): la primera vez solo se pasa con A, de una en una; repetida, Start vuelve. Acaba en negro.
void introShow(bool repetida);
// El final (final_md.c) y el OUTTRO sin vidas. repetida = desde «ver final» (Start sale).
void finalShow(bool repetida);
void outtroShow(void);
void finalFondo53(void);                    // main.c: la sala 53 con la puerta final abierta y sin el objeto (fondo del final)
extern u16 textoTileBase;                   // primer tile de la tipografía que usa textoPinta (por defecto FUENTE_TILE)
void menuMusica(void);                      // la musica del menu, sin reiniciarla si ya suena, y su volumen
void menuMusicaObliga(void);                // tras pantallas que paran el audio (editor de efectos)

void malosDraw(void);
void opGuarda(void);                        // main.c: las opciones a la SRAM (bloque PRF2)
void menusReset(void);                      // estado del menu a cero (al arrancar)                       // main.c: los enemigos como sprites 1-6
