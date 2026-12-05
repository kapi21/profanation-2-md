// Port de Update_Prota (H Prota.asm) y de las rutinas de sprites que usa (H Sprites.asm). Ver prota.h.
// Cada función lleva el nombre de la etiqueta del original. «JP etiqueta» al final de una rutina es una llamada a
// esa función seguida de return: así una rutina llamada que salta a salir2_UP vuelve a quien la llamó, como el RET
// del original. Las tablas de salto (PATH_SALTO_*) salen del original: prota_data.c, generado por
// tools/export_md_prota.py (fuera de git).
#include "prota.h"
#include "prota_data.h"

Prota prota;
ProtaMundo mundo;

#define CHK(b)      ((prota.checks >> (b)) & 1)
#define SET(b)      (prota.checks |= (u8)(1 << (b)))
#define RES(b)      (prota.checks &= (u8)~(1 << (b)))
#define TECLA(b)    ((mundo.teclado0 >> (b)) & 1)

// ---------------------------------------------------------------- H Sprites.asm / H Pantallas-Tiles.asm

// Lee_Durezas. MAPA_DUREZAS: 8 bytes por fila de tiles (Y/8), 4 tiles por byte (X/8). Los 2 bits de cada tile van
// con las columnas 1 y 2 de cada grupo de 4 intercambiadas: así los escribe Asigna_Durezas y así los lee esta rutina.
u8 protaLeeDurezas(u8 y, u8 x)
{
    u8 col = x >> 1;
    u16 off = (u16)(y & 0xF8) + (col >> 2);
    u8 par = (u8)(((col & 1) << 1) | ((col >> 1) & 1));
    if (off >= 128)
    {
        mundo.fuera_mapa++;     // el original leería lo que haya después de MAPA_DUREZAS
        return 0;
    }
    return (mundo.durezas[off] >> (6 - 2 * par)) & 3;
}

// salir_PIADI: choque con una dureza. Devuelve NZ y C. Con mundo.invulnerable (god mode, no está en el original) la
// dureza que mata no marca la muerte y frena como una pared o un suelo.
static u8 salir_PIADI(u8 d)
{
    if (d == BIT_MATAN) { if (!mundo.invulnerable) SET(CHECK_MUERTE); }
    else if (d == BIT_OBJETO) mundo.check_objeto = d;
    return PI_C;
}

// Puedo_Ir_a_Izquierda / Derecha: comprueban la columna de destino en todas las filas de tiles que ocupa el sprite
// (una más si Y no está alineada a 8).
static u8 puedo_columna(u8 c)
{
    u8 l = prota.alto >> 3;
    if (prota.y & 7) l++;
    u8 h = 0;
    do
    {
        u8 d = protaLeeDurezas((u8)(prota.y + h), c);
        if (d) return salir_PIADI(d);
        h += 8;
    } while (--l);
    return PI_C | PI_Z;
}

u8 protaPuedoIzquierda(u8 px)
{
    u8 a = (u8)(prota.x - px);
    if (a >= ANCHO_MAPA_BYTES) return a == ANCHO_MAPA_BYTES ? PI_Z : 0;
    return puedo_columna(a);
}

u8 protaPuedoDerecha(u8 px)
{
    u8 a = (u8)(px + prota.x + prota.ancho);
    if (a >= ANCHO_MAPA_BYTES + 1) return a == ANCHO_MAPA_BYTES + 1 ? PI_Z : 0;
    return puedo_columna((u8)(a - 1));
}

// Puedo_Ir_a_Abajo / Arriba: comprueban la fila de destino en cada byte de X del ancho del sprite.
static u8 puedo_fila(u8 b)
{
    u8 d = 0, e = prota.ancho;
    do
    {
        u8 v = protaLeeDurezas(b, (u8)(prota.x + d));
        if (v) return salir_PIADI(v);
        d++;
    } while (--e);
    return PI_C | PI_Z;
}

u8 protaPuedoAbajo(u8 px)
{
    u8 a = (u8)(px + prota.y + prota.alto);
    if (a >= ALTO_MAPA_PX + 1) return a == ALTO_MAPA_PX + 1 ? PI_Z : 0;
    return puedo_fila((u8)(a - 1));
}

u8 protaPuedoArriba(u8 px)
{
    u8 a = (u8)(prota.y - px);
    if (a >= ALTO_MAPA_BYTES) return a == ALTO_MAPA_BYTES ? PI_Z : 0;
    return puedo_fila(a);
}

// Ajusta_Sprite: lleva Y al siguiente múltiplo de 8
static void Ajusta_Sprite(void)
{
    u8 r = prota.y & 7;
    if (r) prota.y = (u8)(prota.y + 8 - r);
}

// Siguiente_Sprite: frame siguiente, de 0 a _SPR
static void Siguiente_Sprite(void)
{
    u8 a = (u8)(prota.spr_a + 1);
    if (a > prota.spr) a = 0;
    prota.spr_a = a;
}

// ---------------------------------------------------------------- H Prota.asm

static void Toca_FX(u8 n) { mundo.fx = n; }

// salir2_UP: Actualiza_Tabla_INT_cfp/isp/ibp (marca el sprite para capturar fondo, imprimir y volcar).
static void salir2_UP(void) { mundo.tablas++; }

static void Estado_Reposo(void);
static void Estado_Aterrizando(void);
static void inicio_UP(void);

static void pon_animacion(u8 dspr, u8 spr)
{
    prota.dspr = dspr;
    prota.spr = spr;
    prota.spr_a = 0;
}

static void Estado_Reposo(void)
{
    if (CHK(CHECK_PATH)) return;            // si está saltando no reposa
    if (CHK(CHECK_CAYENDO)) return;         // si ya está cayendo no inicia
    if (CHK(CHECK_REPOSO))                  // sal_ER: ya reposando, frame siguiente en los cuadros impares
    {
        if (mundo.pas_interrupcion & 1) Siguiente_Sprite();
        return;
    }
    pon_animacion(DSPR_REPOSO, 47);
    SET(CHECK_REPOSO);
    bool agachado = CHK(CHECK_AGACHAR);
    RES(CHECK_AGACHAR);
    RES(CHECK_ANDAR);
    if (agachado) salir2_UP();              // JP salir2_UP (y su RET vuelve a quien llamó)
}

// Siguiente_Sprite_EA: aterrizando. Con cualquier dirección pulsada se levanta y sigue desde inicio_UP.
static void Siguiente_Sprite_EA(void)
{
    if (TECLA(JOY_DOWN) || TECLA(JOY_UP) || TECLA(JOY_LEFT) || TECLA(JOY_RIGHT))
    {
        RES(CHECK_AGACHAR);                 // fin_EA
        inicio_UP();
        return;
    }
    Siguiente_Sprite();
    if (prota.spr_a) { salir2_UP(); return; }
    Estado_Reposo();
}

static void Estado_Aterrizando(void)
{
    if (CHK(CHECK_AGACHAR)) { Siguiente_Sprite_EA(); return; }
    // El original hace «CALL NZ,Toca_FX» con SND_SUELO, pero la bandera Z viene del BIT CHECK_AGACHAR de arriba
    // (siempre Z aquí): el sonido de aterrizar no suena nunca. Se respeta.
    pon_animacion(DSPR_AGACHAR, 3);
    RES(CHECK_REPOSO);
    RES(CHECK_CAYENDO);
    RES(CHECK_ANDAR);
    RES(CHECK_PATH);
    SET(CHECK_AGACHAR);
    salir2_UP();
}

static void Estado_Andar(void)
{
    if (CHK(CHECK_ANDAR)) { Siguiente_Sprite(); return; }
    pon_animacion(DSPR_ANDAR, 7);
    RES(CHECK_REPOSO);
    RES(CHECK_CAYENDO);
    SET(CHECK_ANDAR);
}

static void Estado_Cayendo(void)
{
    if (CHK(CHECK_CAYENDO)) return;
    pon_animacion(DSPR_CAYENDO, 0);
    SET(CHECK_CAYENDO);
    RES(CHECK_REPOSO);
    RES(CHECK_ANDAR);
}

static void estado_saltar(u8 dspr, u8 spr)
{
    pon_animacion(dspr, spr);
    RES(CHECK_CAYENDO);
    RES(CHECK_REPOSO);
    RES(CHECK_ANDAR);
    Toca_FX(SND_SALTO);
}
#define Estado_Saltar_Lado()        estado_saltar(DSPR_SALTAR_VL, 22)    // derecha e izquierda
#define Estado_Saltar_Lado_Corto()  estado_saltar(DSPR_SALTAR_CVL, 19)
#define Estado_Saltar_Vert()        estado_saltar(DSPR_SALTAR, 12)
#define Estado_Saltar_Vert_Corto()  estado_saltar(DSPR_SALTAR_CORTO, 7)

static void Asigna_Path(const u8 *p)
{
    prota.path = p;
    SET(CHECK_PATH);
}

static void cambio_pantalla(u8 n)
{
    SET(CHECK_CAMBIO);
    mundo.pantalla_siguiente = n;
}

// Haz_Camino: un paso del camino de salto. Por paso, 2 bytes: horizontal (nibble bajo derecha, alto izquierda) y
// vertical (bajo abajo, alto arriba); 255 acaba. La izquierda y la arriba se comprueban aunque su nibble sea 0.
static void Haz_Camino(void)
{
    const u8 *hl = prota.path;
    u8 r;
    if (hl[0] == 255) goto fin_HC;
    if (hl[0] != 0)
    {
        if (hl[0] & 0x0F)                                       // derecha_HC
        {
            r = protaPuedoDerecha(hl[0] & 0x0F);
            if (!(r & PI_C))
            {
                if (mundo.nav[1] == 255) goto vertical_HC;
                cambio_pantalla(mundo.nav[1]);
                prota.x = prota.antx = 0;
                hl++;
                goto fin1_HC;
            }
            if (!(r & PI_Z)) goto vertical_HC;
            prota.x = (u8)(prota.x + (hl[0] & 0x0F));
        }
        r = protaPuedoIzquierda(hl[0] >> 4);                    // izquierda_HC
        if (!(r & PI_C))
        {
            if (mundo.nav[0] == 255) goto vertical_HC;
            cambio_pantalla(mundo.nav[0]);
            prota.x = prota.antx = (u8)(ANCHO_MAPA_BYTES - prota.ancho);
            hl++;
            goto fin1_HC;
        }
        if (!(r & PI_Z)) goto vertical_HC;
        prota.x = (u8)(prota.x - (hl[0] >> 4));
    }
vertical_HC:
    hl++;
    if (hl[0] == 0) goto fin1_HC;
    if (hl[0] & 0x0F)                                           // abajo_HC
    {
        r = protaPuedoAbajo(hl[0] & 0x0F);
        if (!(r & PI_C))
        {
            if (mundo.nav[3] == 255) goto fin1_HC;
            cambio_pantalla(mundo.nav[3]);
            prota.y = prota.anty = 0;
            goto fin1_HC;
        }
        if (!(r & PI_Z)) goto fin_HC;                           // suelo: aterriza
        prota.y = (u8)(prota.y + (hl[0] & 0x0F));
    }
    r = protaPuedoArriba(hl[0] >> 4);                           // arriba_HC
    if (!(r & PI_C))
    {
        if (mundo.nav[2] == 255) goto fin1_HC;
        cambio_pantalla(mundo.nav[2]);
        prota.y = prota.anty = (u8)(ALTO_MAPA_BYTES - prota.alto);
        goto fin1_HC;
    }
    if (!(r & PI_Z)) goto fin1_HC;                              // techo: sigue el camino sin subir
    prota.y = (u8)(prota.y - (hl[0] >> 4));
fin1_HC:
    hl++;
    prota.path = hl;
    Siguiente_Sprite();
    return;
fin_HC:
    RES(CHECK_PATH);
    Estado_Aterrizando();
}

static void salir_UP(void)
{
    Estado_Reposo();
    salir2_UP();
}

static void salir_path_UP(void)
{
    Haz_Camino();
    if (CHK(CHECK_AGACHAR)) { salir2_UP(); return; }
    salir_UP();
}

static void abajo_UP(void)
{
    if (!TECLA(JOY_DOWN)) { salir_UP(); return; }
    if (CHK(CHECK_PATH)) { salir_UP(); return; }    // (aquí el original va a salir_UP, no a salir_path_UP)
    Estado_Saltar_Vert_Corto();                     // salto corto
    Asigna_Path(PATH_SALTO_VERTICAL_CORTO);
    salir_UP();
}

static void arriba_UP(void)
{
    if (!TECLA(JOY_UP)) { abajo_UP(); return; }
    if (CHK(CHECK_PATH)) { salir_path_UP(); return; }
    Estado_Saltar_Vert();                           // salto largo
    Asigna_Path(PATH_SALTO_VERTICAL);
    salir_UP();
}

static void salto_lado(bool corto, const u8 *path)
{
    if (CHK(CHECK_PATH)) { salir_path_UP(); return; }
    if (corto) Estado_Saltar_Lado_Corto(); else Estado_Saltar_Lado();
    Asigna_Path(path);
    salir2_UP();
}

static void izquierda_UP(void)
{
    if (!TECLA(JOY_LEFT))                           // no_mueve_der_e_izq_UP
    {
        RES(CHECK_ANDAR);
        Estado_Reposo();
        arriba_UP();
        return;
    }
    prota.mirada = IZQUIERDA;
    if (TECLA(JOY_UP)) { salto_lado(false, PATH_SALTO_VERTICAL_IZQDA); return; }
    if (TECLA(JOY_DOWN)) { salto_lado(true, PATH_SALTO_VERTICAL_IZQDA_CORTO); return; }
    u8 r = protaPuedoIzquierda(1);
    if (!(r & PI_C))                                // inicio_cambio_pantalla_Iz_UP
    {
        if (mundo.nav[0] != 255)
        {
            cambio_pantalla(mundo.nav[0]);
            prota.x = prota.antx = (u8)(ANCHO_MAPA_BYTES - prota.ancho);
        }
        arriba_UP();
        return;
    }
    if (!(r & PI_Z)) { salir_UP(); return; }
    Estado_Andar();
    prota.x--;
    salir2_UP();
}

static void derecha_UP(void)
{
    if (!TECLA(JOY_RIGHT)) { izquierda_UP(); return; }
    prota.mirada = DERECHA;
    if (TECLA(JOY_UP)) { salto_lado(false, PATH_SALTO_VERTICAL_DCHA); return; }
    if (TECLA(JOY_DOWN)) { salto_lado(true, PATH_SALTO_VERTICAL_DCHA_CORTO); return; }
    u8 r = protaPuedoDerecha(1);
    if (!(r & PI_C))                                // inicio_cambio_pantalla_De_UP
    {
        if (mundo.nav[1] != 255)
        {
            cambio_pantalla(mundo.nav[1]);
            prota.x = prota.antx = 0;
        }
        arriba_UP();
        return;
    }
    if (!(r & PI_Z)) { salir_UP(); return; }
    Estado_Andar();
    prota.x++;
    salir2_UP();
}

static void inicio_UP(void)
{
    if (CHK(CHECK_AGACHAR)) { Estado_Aterrizando(); return; }
    derecha_UP();
}

void protaUpdate(void)
{
    if (mundo.semaforo != mundo.dificultad)         // salir1_UP
    {
        mundo.semaforo++;
        salir2_UP();
        return;
    }
    mundo.semaforo = 0;

    if (CHK(CHECK_PATH)) { salir_path_UP(); return; }
    u8 r = protaPuedoAbajo(GRAVEDAD);
    if (!(r & PI_C))                                // inicio_cambio_pantalla_ab_UP
    {
        if (mundo.nav[3] == 255) { derecha_UP(); return; }
        cambio_pantalla(mundo.nav[3]);
        prota.y = prota.anty = 0;
        salir_UP();
        return;
    }
    if (!(r & PI_Z)) { inicio_UP(); return; }       // hay suelo
    prota.y = (u8)(prota.y + GRAVEDAD);             // cae
    Estado_Cayendo();
    r = protaPuedoAbajo(GRAVEDAD);
    if ((r & PI_Z) || !(r & PI_C)) { salir_UP(); return; }
    Ajusta_Sprite();                                // toca suelo: se ajusta a la fila y aterriza
    RES(CHECK_CAYENDO);
    Estado_Aterrizando();
    salir2_UP();
}
