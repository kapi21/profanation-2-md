// Pruebas en PC de opciones.c: valores por defecto, SRAM (PRF2) en bytes, migracion de PRF1, mando -> TECLADO0,
// volumen (TL) y zonas que se ofrecen al jugar.
#include <stdio.h>
#include <string.h>
#include "opciones.h"
#include "prota.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

static bool esDefecto(const Opciones *o)
{
    Opciones d;
    opDefecto(&d);
    return memcmp(o, &d, sizeof(d)) == 0;
}

static void test_defecto(void)
{
    Opciones o;
    memset(&o, 0x55, sizeof(o));
    opDefecto(&o);
    CHECK(o.idioma == IDIOMA_ES);
    CHECK(o.volMusica == 7 && o.volFx == 7);
    CHECK(o.botones == 0 && o.cruceta == 1 && o.colores == 0 && o.modoMD == 0 && o.zonas == 0);
}

static void test_ida_vuelta(void)
{
    Opciones a = {IDIOMA_EN, 3, 0, 1, 0, 1, 1, 5}, b;
    u8 buf[OP_SRAM_BYTES];
    opEscribe(&a, buf);
    CHECK(buf[0] == 'P' && buf[1] == 'R' && buf[2] == 'F' && buf[3] == '2');
    CHECK(opLee(&b, buf));
    CHECK(memcmp(&a, &b, sizeof(a)) == 0);
}

static void test_sram_basura(void)
{
    Opciones o, a = {IDIOMA_EN, 3, 0, 1, 0, 1, 1, 5};
    u8 buf[OP_SRAM_BYTES];
    memset(buf, 0xFF, sizeof(buf));
    memset(&o, 0x33, sizeof(o));
    CHECK(!opLee(&o, buf));
    CHECK(esDefecto(&o));
    memset(buf, 0x00, sizeof(buf));
    memset(&o, 0x33, sizeof(o));
    CHECK(!opLee(&o, buf));
    CHECK(esDefecto(&o));
    for (u8 i = 0; i < 13; i++)             /* marca, datos y suma: cualquier byte cambiado se detecta */
    {
        opEscribe(&a, buf);
        buf[i] ^= 0x01;
        memset(&o, 0x33, sizeof(o));
        CHECK(!opLee(&o, buf));
        CHECK(esDefecto(&o));
    }
}

static void test_fuera_de_rango(void)
{
    Opciones a = {IDIOMA_ES, 9, 7, 0, 1, 0, 0, 0}, o;   /* volMusica 9: opEscribe lo escribe tal cual */
    u8 buf[OP_SRAM_BYTES];
    opEscribe(&a, buf);
    CHECK(!opLee(&o, buf));
    CHECK(esDefecto(&o));
    Opciones z = {IDIOMA_ES, 7, 7, 0, 1, 0, 0, 8};      /* zonas: solo los bits 0-2 */
    opEscribe(&z, buf);
    CHECK(!opLee(&o, buf));
    Opciones i = {2, 7, 7, 0, 1, 0, 0, 0};              /* idioma: solo ES y EN */
    opEscribe(&i, buf);
    CHECK(!opLee(&o, buf));
}

static void test_migra_prf1(void)
{
    Opciones o;
    opDefecto(&o);
    opMigraPrf1(&o, 1);
    CHECK(o.colores == 1 && o.cruceta == 0);
    opMigraPrf1(&o, 0);
    CHECK(o.colores == 0 && o.cruceta == 1);
}

#define LARGO (1 << JOY_UP)
#define CORTO (1 << JOY_DOWN)

static void test_teclado(void)
{
    Opciones o;
    opDefecto(&o);                          /* botones 0, cruceta 1 */
    CHECK(opTeclado(&o, BUTTON_B) == LARGO);
    CHECK(opTeclado(&o, BUTTON_A) == CORTO);
    CHECK(opTeclado(&o, BUTTON_UP) == LARGO);
    CHECK(opTeclado(&o, BUTTON_DOWN) == CORTO);
    CHECK(opTeclado(&o, BUTTON_C) == 0 && opTeclado(&o, BUTTON_START) == 0);
    o.botones = 1;
    CHECK(opTeclado(&o, BUTTON_A) == LARGO);
    CHECK(opTeclado(&o, BUTTON_B) == CORTO);
    CHECK(opTeclado(&o, BUTTON_UP) == LARGO);   /* la cruceta no se intercambia */
    CHECK(opTeclado(&o, BUTTON_DOWN) == CORTO);
    o.cruceta = 0;
    CHECK(opTeclado(&o, BUTTON_UP) == 0);
    CHECK(opTeclado(&o, BUTTON_DOWN) == 0);
    CHECK(opTeclado(&o, BUTTON_LEFT) == (1 << JOY_LEFT));
    CHECK(opTeclado(&o, BUTTON_RIGHT) == (1 << JOY_RIGHT));
    CHECK(opTeclado(&o, BUTTON_RIGHT | BUTTON_A) == ((1 << JOY_RIGHT) | LARGO));
}

static void test_tl_volumen(void)
{
    CHECK(tlVolumen(20, 7) == 20);
    CHECK(tlVolumen(20, 6) == 24);
    CHECK(tlVolumen(20, 1) == 44);
    CHECK(tlVolumen(20, 0) == 127);
    CHECK(tlVolumen(127, 7) == 127);
    CHECK(tlVolumen(120, 1) == 127);
    CHECK(tlVolumen(0, 0) == 127);
}

static void test_zonas_ofrecidas(void)
{
    u8 l[4];
    CHECK(zonasOfrecidas(0, l) == 0);
    CHECK(zonasOfrecidas(1, l) == 2 && l[0] == ZONA_TEMPLO && l[1] == ZONA_SELVA);
    CHECK(zonasOfrecidas(3, l) == 3 && l[2] == ZONA_HIELO);
    CHECK(zonasOfrecidas(5, l) == 3 && l[0] == ZONA_TEMPLO && l[1] == ZONA_SELVA && l[2] == ZONA_FUEGO);
    CHECK(zonasOfrecidas(7, l) == 4 && l[3] == ZONA_FUEGO);
}

static void test_intro_vista(void)
{
    u8 b[INTRO_SRAM_BYTES] = {0, 0, 0, 0};
    CHECK(!introVista(b));                  /* SRAM sin estrenar: a ceros o a unos */
    memset(b, 0xFF, sizeof(b));
    CHECK(!introVista(b));
    introMarca(b);
    CHECK(introVista(b) && memcmp(b, "INTR", 4) == 0);
    b[3] ^= 1;
    CHECK(!introVista(b));
}

static void test_final_vista(void)
{
    u8 b[FINAL_SRAM_BYTES] = {0, 0, 0, 0};
    CHECK(!finalVista(b));
    memset(b, 0xFF, sizeof(b));
    CHECK(!finalVista(b));
    finalMarca(b);
    CHECK(finalVista(b) && memcmp(b, "FINL", 4) == 0);
    b[0] ^= 1;
    CHECK(!finalVista(b));
}

int main(void)
{
    test_defecto();
    test_ida_vuelta();
    test_sram_basura();
    test_fuera_de_rango();
    test_migra_prf1();
    test_teclado();
    test_tl_volumen();
    test_zonas_ofrecidas();
    test_intro_vista();
    test_final_vista();
    if (fails) { printf("test_opciones: %d fallos de %d\n", fails, total); return 1; }
    printf("test_opciones: %d de %d pruebas bien\n", total, total);
    return 0;
}
