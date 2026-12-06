// El prota (Abu): port de Update_Prota y lo que llama (H Prota.asm 22-469, H Sprites.asm 52-97 y 350-560,
// Lee_Durezas en H Pantallas-Tiles.asm). Sin SGDK: se compila igual en la ROM y en PC (md/tests, gcc -DHOST_TEST).
//
// Se mantiene la estructura del original: cada etiqueta es una función y los saltos entre rutinas (JP salir2_UP
// desde una rutina llamada, JP inicio_UP desde Estado_Aterrizando...) se reproducen tal cual, con los mismos
// efectos. Las banderas de los Puedo_Ir_* (Z = puede, C = no cambia de pantalla) se devuelven en un u8.
//
// Ritmo: en el original Update_Prota se llama una vez por cuadro (myInt0, 50 Hz) y solo actualiza cuando
// SEMAFORO_SPR_INT_PROTA llega a DIFICULTAD (2): un paso cada 3 cuadros. Pas_Interrupcion sube 1 por cuadro (myInt5).
#pragma once
#ifdef HOST_TEST
#include <stdint.h>
#include <stdbool.h>
typedef int16_t s16; typedef uint16_t u16; typedef uint8_t u8; typedef int32_t s32; typedef uint32_t u32;
#else
#include <genesis.h>
#endif

// Constantes del original (H Constantes.asm)
#define GRAVEDAD            8
#define ANCHO_MAPA_BYTES    64      // 32 tiles x 2 bytes de modo 0
#define ALTO_MAPA_BYTES     128     // 16 tiles x 8 líneas
#define ALTO_MAPA_PX        128
#define DERECHA             0
#define IZQUIERDA           1

// Bits de TECLADO0 (los traduce el mando de la MD)
#define JOY_UP              0
#define JOY_DOWN            1
#define JOY_LEFT            2
#define JOY_RIGHT           3

// Bits de _CHECKS del prota
#define CHECK_PATH          0       // en un camino (salto)
#define CHECK_REPOSO        1
#define CHECK_ANDAR         2
#define CHECK_CAYENDO       3
#define CHECK_MUERTE        4       // ha tocado una dureza que mata
#define CHECK_AGACHAR       5       // aterrizando
#define CHECK_CAMBIO        6       // cambia de pantalla

// Durezas (2 bits por tile en MAPA_DUREZAS)
#define BIT_TOTAL           1
#define BIT_MATAN           2
#define BIT_OBJETO          3

// Efectos (Toca_FX)
#define SND_SALTO           1

// Animaciones (DSPR_PROTA_*): en el original son punteros a la lista de frames; aquí, un número.
enum
{
    DSPR_REPOSO, DSPR_ANDAR, DSPR_CAYENDO, DSPR_AGACHAR,
    DSPR_SALTAR, DSPR_SALTAR_CORTO, DSPR_SALTAR_VL, DSPR_SALTAR_CVL,
    DSPR_NUM,
    DSPR_OTRO = 255                 // cualquier otra (muerte...): no la pone Update_Prota
};

// SPRITE0 (los campos que usa Update_Prota; _BUFF, _UPD, _ICAD y _CAD no los toca)
typedef struct
{
    u8 id, ancho, alto;
    u8 x, antx;                     // X en bytes de modo 0 (2 píxeles del CPC = 4 de la MD)
    u8 y, anty;                     // Y en líneas
    u8 dspr;                        // animación (DSPR_*)
    u8 spr, spr_a;                  // último frame de la animación y frame actual
    u8 mirada;                      // DERECHA / IZQUIERDA
    const u8 *path;                 // paso actual del camino de salto (PATH_SALTO_*)
    u8 checks;
    u8 vidas;
} Prota;

// Variables globales del original que lee o escribe
typedef struct
{
    u8 teclado0;                    // TECLADO0
    u8 pas_interrupcion;            // Pas_Interrupcion
    u8 semaforo;                    // SEMAFORO_SPR_INT_PROTA
    u8 dificultad;                  // DIFICULTAD (2)
    u8 nav[4];                      // DATOS_PANTALLA_ACTUAL: izq, der, arr, aba (255 = nada)
    u8 pantalla_siguiente;          // Pantalla_Siguiente
    u8 check_objeto;                // CHECK_OBJETO
    const u8 *durezas;              // MAPA_DUREZAS (128 bytes, formato del original)
    u8 fx;                          // último efecto pedido con Toca_FX (0 = ninguno); lo vacía quien lo toca
    u16 tablas;                     // veces que se pasa por salir2_UP (en el original marca el sprite para redibujar)
    u16 fuera_mapa;                 // lecturas de durezas fuera de MAPA_DUREZAS (no debería pasar)
    u8 final;                       // Final_Trigger: se ha tocado el objeto final (la MD enseña un fin provisional)
    u8 invulnerable;                // extra de la MD (modo desarrollo, god mode): las durezas que matan son pared
} ProtaMundo;

extern Prota prota;
extern ProtaMundo mundo;

// Update_Prota (con el semáforo incluido): llamar una vez por cuadro.
void protaUpdate(void);

// Rutinas sueltas, expuestas para las pruebas
u8 protaLeeDurezas(u8 y, u8 x);     // Lee_Durezas: BC = (y, x) -> BIT_*
#define PI_C 1                      // acarreo: no hay cambio de pantalla
#define PI_Z 2                      // cero: puede ir
u8 protaPuedoIzquierda(u8 px);
u8 protaPuedoDerecha(u8 px);
u8 protaPuedoAbajo(u8 px);
u8 protaPuedoArriba(u8 px);
