// Ajustes de los efectos (ver fxajuste.h).
#include "fxajuste.h"

// 2^(n/12) en 12 bits de fraccion
static const u16 RAZON[12] = {4096, 4340, 4598, 4871, 5161, 5468, 5793, 6137, 6502, 6889, 7298, 7732};

void fxaDefecto(FxAjuste *a, u8 efecto, u8 patch)
{
    a->tono = 0; a->dur = 100; a->vol = 7; a->ruido = 1; a->timbre = patch;
    if (efecto == 0) { a->tono = 3; a->timbre = 1; }    // salto y muerte: afinados por Jaime en consola (7-dic)
    if (efecto == 1) a->dur = 75;
}

static s16 octava(s8 tono) { return (tono + 24) / 12 - 2; }        // redondeo hacia abajo (tono >= -24)

u16 fxaFm(u16 fr, s8 tono)
{
    if (!tono) return fr;
    s16 oct = octava(tono), bloque = (fr >> 11) + oct;
    u32 f = ((u32)(fr & 2047) * RAZON[tono - oct * 12]) >> 12;
    while (f > 2047) { f >>= 1; bloque++; }
    if (bloque > 7) { f <<= bloque - 7; bloque = 7; if (f > 2047) f = 2047; }
    if (bloque < 0) { f >>= -bloque; bloque = 0; }
    return (u16)((bloque << 11) | f);
}

u16 fxaPsg(u16 n, s8 tono)
{
    s16 oct = octava(tono);
    u16 razon = RAZON[tono - oct * 12];
    u32 p = ((u32)n * 4096 + razon / 2) / razon;
    if (oct > 0) p >>= oct; else p <<= -oct;
    return p > 1023 ? 1023 : p < 1 ? 1 : (u16)p;
}

u16 fxaCuadros(u16 frames, u8 dur)
{
    u16 n = (u16)((u32)frames * dur / 100);
    return n ? n : 1;
}

u16 fxaFuente(u16 t, u8 dur, u16 frames)
{
    u16 f = (u16)((u32)t * 100 / dur);
    return f < frames ? f : frames - 1;
}

static u8 suma(const u8 *b, u16 n)
{
    u8 s = 0;
    for (u16 i = 0; i < n; i++) s += b[i];
    return (u8)~s;
}

#define FXA_FIN     (4 + FXA_NUM * 5)

void fxaEscribe(const FxAjuste a[FXA_NUM], u8 buf[FXA_SRAM_BYTES])
{
    for (u8 i = 0; i < FXA_SRAM_BYTES; i++) buf[i] = 0;
    buf[0] = 'S'; buf[1] = 'F'; buf[2] = 'X'; buf[3] = '1';
    for (u8 i = 0; i < FXA_NUM; i++)
    {
        u8 *d = buf + 4 + i * 5;
        d[0] = (u8)a[i].tono; d[1] = a[i].dur; d[2] = a[i].vol; d[3] = a[i].ruido; d[4] = a[i].timbre;
    }
    buf[FXA_FIN] = suma(buf, FXA_FIN);
}

bool fxaLee(FxAjuste a[FXA_NUM], const u8 buf[FXA_SRAM_BYTES], const u8 patch[FXA_NUM])
{
    bool bien = buf[0] == 'S' && buf[1] == 'F' && buf[2] == 'X' && buf[3] == '1' && buf[FXA_FIN] == suma(buf, FXA_FIN);
    for (u8 i = 0; bien && i < FXA_NUM; i++)
    {
        const u8 *d = buf + 4 + i * 5;
        s8 tono = (s8)d[0];
        bien = tono >= -FXA_TONO_MAX && tono <= FXA_TONO_MAX && d[1] >= FXA_DUR_MIN && d[1] <= FXA_DUR_MAX &&
               d[2] <= 7 && d[3] <= 1 && (patch[i] == FXA_PSG ? d[4] == FXA_PSG : d[4] < FXA_TIMBRES);
        a[i].tono = tono; a[i].dur = d[1]; a[i].vol = d[2]; a[i].ruido = d[3]; a[i].timbre = d[4];
    }
    if (!bien)
        for (u8 i = 0; i < FXA_NUM; i++) fxaDefecto(&a[i], i, patch[i]);
    return bien;
}
