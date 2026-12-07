// Pruebas en PC de fxajuste.c: tono (FM y PSG), duracion y bloque de SRAM.
#include <stdio.h>
#include <string.h>
#include "fxajuste.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

static const u8 PATCH[FXA_NUM] = {0, FXA_PSG, 2, 1, 0, 2, 0, 1};

static double hz(u16 fr) { return (fr & 2047) * (double)(1 << (fr >> 11)); }   // proporcional a la frecuencia real

static void test_tono(void)
{
    u16 fr = (4 << 11) | 700;
    CHECK(fxaFm(fr, 0) == fr);
    CHECK(fxaFm(0x3ED4, 0) == 0x3ED4);
    CHECK(hz(fxaFm(fr, 12)) == 2 * hz(fr));
    CHECK(hz(fxaFm(fr, -12)) == hz(fr) / 2);
    double r = hz(fxaFm(fr, 7)) / hz(fr);               // una quinta
    CHECK(r > 1.49 && r < 1.51);
    for (int t = -12; t <= 12; t++)                     // extremos: sin dar la vuelta
    {
        u16 alto = fxaFm((7 << 11) | 2000, t), bajo = fxaFm((0 << 11) | 5, t);
        CHECK(alto <= 0x3FFF && bajo <= 0x3FFF);
        if (t > 0) CHECK(hz(alto) >= hz((7 << 11) | 2000));
        if (t < 0) CHECK(hz(bajo) <= hz(5));
    }
    CHECK(fxaPsg(268, 0) == 268);
    CHECK(fxaPsg(268, 12) == 134);
    CHECK(fxaPsg(268, -12) == 536);
    CHECK(fxaPsg(1023, -12) == 1023);
    CHECK(fxaPsg(1, 12) == 1);
}

static void test_duracion(void)
{
    CHECK(fxaCuadros(60, 100) == 60 && fxaCuadros(60, 50) == 30 && fxaCuadros(60, 200) == 120);
    CHECK(fxaCuadros(1, 50) == 1);
    for (u16 dur = FXA_DUR_MIN; dur <= FXA_DUR_MAX; dur += FXA_DUR_PASO)
        for (u16 f = 1; f <= 101; f++)
            for (u16 t = 0; t < fxaCuadros(f, dur); t++) CHECK(fxaFuente(t, dur, f) < f);
    CHECK(fxaFuente(17, 100, 60) == 17);
    CHECK(fxaFuente(3, 200, 60) == 1 && fxaFuente(3, 50, 60) == 6);
}

static bool deFabrica(const FxAjuste a[FXA_NUM])
{
    for (int i = 0; i < FXA_NUM; i++)
        if (a[i].tono != (i == 0 ? 3 : 0) || a[i].dur != (i == 1 ? 75 : 100) || a[i].vol != 7 || a[i].ruido != 1 ||
            a[i].timbre != (i == 0 ? 1 : PATCH[i])) return false;        // salto y muerte, afinados en consola
    return true;
}

static void test_sram(void)
{
    FxAjuste a[FXA_NUM], b[FXA_NUM];
    u8 buf[FXA_SRAM_BYTES], mal[FXA_SRAM_BYTES];
    for (int i = 0; i < FXA_NUM; i++) fxaDefecto(&a[i], i, PATCH[i]);
    CHECK(deFabrica(a));
    a[1].tono = -5; a[1].dur = 175; a[1].vol = 3; a[1].ruido = 0; a[3].timbre = 6; a[7].tono = 12;
    fxaEscribe(a, buf);
    CHECK(fxaLee(b, buf, PATCH));
    CHECK(memcmp(a, b, sizeof(a)) == 0);

    memset(mal, 0xFF, sizeof(mal));                     // SRAM sin usar
    CHECK(!fxaLee(b, mal, PATCH) && deFabrica(b));
    memcpy(mal, buf, sizeof(buf)); mal[6] ^= 1;         // suma mal
    CHECK(!fxaLee(b, mal, PATCH) && deFabrica(b));
    a[0].dur = 30; fxaEscribe(a, mal);                  // valor fuera de rango
    CHECK(!fxaLee(b, mal, PATCH) && deFabrica(b));
    a[0].dur = 100; a[1].timbre = 2; fxaEscribe(a, mal); // timbre FM en un efecto del PSG
    CHECK(!fxaLee(b, mal, PATCH) && deFabrica(b));
}

int main(void)
{
    test_tono();
    test_duracion();
    test_sram();
    printf("fxajuste: %d de %d bien\n", total - fails, total);
    return fails ? 1 : 0;
}
