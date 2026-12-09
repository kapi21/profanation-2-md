#include <genesis.h>
#include "sound.h"
#include "opciones.h"

// Música: canales FM 1-3 (YM2612, parte 0); efectos: canales FM 4-5 (parte 1); el ruido de ambos, al canal 3 del PSG.
// La muerte (fxPatch = FX_PSG) va al canal de tono 0 del PSG.
// Port del reproductor de OPA (sound.c): la HInt (cada 48 líneas) lleva un acumulador que da 50 Hz exactos en PAL y NTSC, y
// el YM solo se toca desde soundTick, con el bus del Z80 pedido (si no, en consola no suena). Las demás funciones solo encolan.
static const SongDef* sSong = NULL;
static const SongDef* sSongReq = NULL;
static volatile bool sSongStop = FALSE;
static u16 sPos = 0;
static bool mKeyed[3] = { FALSE, FALSE, FALSE };
static u16 mFr[3] = { 0xFFFF, 0xFFFF, 0xFFFF };
static u8 mTl[3] = { 0xFF, 0xFF, 0xFF };

static const FmPatch fmPatches[7] = {      // timbres de OPA: 0 lead, 1 grave metálico, 2 campana, 3 bajo, 4 lead música, 5 pad, 6 bajo del juego
    { (1 << 3) | 4, { { 0x01, 42, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x02, 48, 31, 0, 0, 0x0F }, { 0x02, 20, 31, 0, 0, 0x0F } } },
    { (3 << 3) | 4, { { 0x01, 34, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x03, 38, 31, 0, 0, 0x0F }, { 0x01, 22, 31, 0, 0, 0x0F } } },
    { (0 << 3) | 4, { { 0x07, 42, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x05, 48, 31, 0, 0, 0x0F }, { 0x31, 8, 31, 0, 0, 0x0F } } },
    { (3 << 3) | 4, { { 0x01, 34, 31, 10, 0, 0x58 }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x01, 38, 31, 8, 0, 0x58 }, { 0x01, 18, 31, 0, 0, 0x0F } } },
    { (4 << 3) | 4, { { 0x01, 30, 31, 6, 0, 0x48 }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x02, 36, 31, 6, 0, 0x48 }, { 0x02, 12, 31, 0, 0, 0x0F } } },
    { (2 << 3) | 4, { { 0x01, 46, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x31, 50, 31, 0, 0, 0x0F }, { 0x31, 6, 31, 0, 0, 0x0F } } },
    { (4 << 3) | 4, { { 0x01, 30, 31, 10, 0, 0x58 }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x01, 34, 31, 8, 0, 0x58 }, { 0x31, 8, 31, 0, 0, 0x0F } } },
};

// Niveles (pruebas en consola, 6-dic): la música sube 8 pasos de TL (6 dB) y los efectos se igualan al de la gota (parche 2,
// el que se dio por bueno): los parches 0 y 1 tienen las portadoras más bajas y se les quita esa diferencia.
#define MUSICA_MAS    8
static const u8 fxMas[7] = { 12, 14, 0, 0, 0, 0, 0 };
// Subida de todos los efectos (7-dic, pedida en consola): unos 6 dB, en el FM (pasos de TL) y en el PSG (atenuacion)
#define FX_MAS        8
#define FX_PSG_MAS    3

static const FxDef* fmFx[2] = { NULL, NULL };
static u16 fmPos[2] = { 0, 0 };
static bool fmKeyOn[2] = { FALSE, FALSE };
static u8 fmPat[2] = { 0, 0 };
static u8 fmId[2] = { 0, 0 };
FxAjuste fxAjustes[FXA_NUM];
// Efectos en el tono del PSG: uno por canal (el del AY que usa cada efecto en el original; la música cede ese tono mientras suena).
// Todos los efectos (9-dic, a gusto de Jaime en consola: suena mucho mas al CPC); con -DEFECTOS_FM, como antes: en FM
// (canales 4-5) y solo la muerte en el tono 0 del PSG.
static const FxDef* volatile psgFx[3] = { NULL, NULL, NULL };
static u16 psgPos[3] = { 0, 0, 0 };
static u8 psgId[3] = { 0, 0, 0 };
static volatile u8 fmQ[4];
static volatile u8 fmQh = 0, fmQt = 0;

void fxPlay(u8 snd)
{
    if (snd == 0 || snd > NUM_FX) return;
    u8 h = fmQh;
    if (((h + 1) & 3) != fmQt) { fmQ[h] = snd - 1; fmQh = (h + 1) & 3; }
}

void songPlay(const SongDef* sg) { sSongStop = FALSE; sSongReq = sg; }

// Volumen (opciones, 0-7): 7 = los niveles de arriba; cada paso por debajo, TL +4 (tlVolumen) y el ruido 1 de atenuación más
static volatile u8 vMus = 7, vFx = 7;

void soundVolume(u8 musica, u8 fx) { vMus = musica > 7 ? 7 : musica; vFx = fx > 7 ? 7 : fx; }

static u8 attPsg(u8 att, u8 vol)         // atenuación del PSG (15 = callado) con el volumen de opciones
{
    return vol == 0 ? 15 : att + (7 - vol) > 15 ? 15 : att + (7 - vol);
}

// Subida de la música en PSG (9-dic, pedida en consola: sonaba algo baja): 2 pasos de 2 dB menos de atenuación (15 = callado sigue)
#ifndef MUSICA_FM
#define MUSICA_PSG_MAS 2
static u8 attMusica(u8 att)
{
    return att >= 15 ? 15 : att > MUSICA_PSG_MAS ? att - MUSICA_PSG_MAS : 0;
}
#endif

static u8 attNoise(u8 nz, u8 vol)        // ruido del PSG: atenuación en el nibble alto
{
    return (attPsg(nz >> 4, vol) << 4) | (nz & 15);
}

static u8 attFx(u8 att)                  // atenuación de un efecto en el PSG con la subida (15 sigue callado)
{
    return att >= 15 ? 15 : att > FX_PSG_MAS ? att - FX_PSG_MAS : 0;
}

static u8 ruidoFx(u8 nz) { return (attFx(nz >> 4) << 4) | (nz & 15); }

static void fmInit(void)
{
    u16 bus = Z80_getAndRequestBus(TRUE);
    YM2612_writeReg(0, 0x22, 0);        // LFO fuera
    YM2612_writeReg(0, 0x27, 0);        // canal 3 en modo normal
    YM2612_writeReg(0, 0x2B, 0);        // sin DAC
    YM2612_writeReg(0, 0x28, 0x04); YM2612_writeReg(0, 0x28, 0x05);
    if (!bus) Z80_releaseBus();
}

static void fmLoadP(u8 part, u8 c, u8 pat)
{
    static const u8 OFF[4] = { 0, 8, 4, 12 };        // operadores 1,2,3,4 en el orden de registros del YM2612
    const FmPatch* p = &fmPatches[pat];
    for (u8 o = 0; o < 4; o++)
    {
        u8 r = OFF[o] + c;
        YM2612_writeReg(part, 0x30 + r, p->op[o][0]); YM2612_writeReg(part, 0x40 + r, p->op[o][1]);
        YM2612_writeReg(part, 0x50 + r, p->op[o][2]); YM2612_writeReg(part, 0x60 + r, p->op[o][3]);
        YM2612_writeReg(part, 0x70 + r, p->op[o][4]); YM2612_writeReg(part, 0x80 + r, p->op[o][5]);
        YM2612_writeReg(part, 0x90 + r, 0);
    }
    YM2612_writeReg(part, 0xB0 + c, p->fbAlg);
    YM2612_writeReg(part, 0xB4 + c, 0xC0);              // salida izquierda y derecha
}

static void soundTick(void)          // un paso de 50 Hz (lo llama la HInt con un acumulador)
{
    u16 bus = Z80_getAndRequestBus(TRUE);
    // --- efectos nuevos ---
    while (fmQt != fmQh)
    {
        u8 id = fmQ[fmQt]; fmQt = (fmQt + 1) & 3;
        const FxDef* fp = NULL;
#ifndef EFECTOS_FM
        fp = &fxsPsg[id];
#else
        if (fxPatch[id] == FX_PSG) fp = &fxs[id];
#endif
        if (fp) { psgFx[fp->ch] = fp; psgId[fp->ch] = id; psgPos[fp->ch] = 0; continue; }
        u8 c = !fmFx[0] ? 0 : !fmFx[1] ? 1 : (fmPos[0] >= fmPos[1] ? 0 : 1);        // canal libre o el que lleva más tiempo sonando
        YM2612_writeReg(0, 0x28, 0x04 + c);
        u8 pat = fxAjustes[id].timbre;
        fmLoadP(1, c, pat);
        fmFx[c] = &fxs[id]; fmPos[c] = 0; fmPat[c] = pat; fmId[c] = id;
        fmKeyOn[c] = FALSE;
    }
    // --- música (FM canales 1-3 + ruido PSG) ---
    if (sSongStop) { sSongStop = FALSE; sSong = NULL; for (u8 c = 0; c < 3; c++) { YM2612_writeReg(0, 0x28, c); mKeyed[c] = FALSE; } }
    if (sSongReq)
    {
        sSong = sSongReq; sSongReq = NULL; sPos = 0;
        for (u8 c = 0; c < 3; c++) { YM2612_writeReg(0, 0x28, c); fmLoadP(0, c, sSong->patch[c]); mKeyed[c] = FALSE; mFr[c] = 0xFFFF; mTl[c] = 0xFF; }
    }
    const u8* m = NULL;
    u8 nz = 0xF0;
#ifndef MUSICA_FM               /* la música en los tres tonos del PSG, como el AY del original (con -DMUSICA_FM, en FM) */
    if (sSong) { m = sSong->psg + (u32)sPos * 7; if (++sPos >= sSong->frames) sPos = sSong->loopTo; }
    if (m)
    {
        for (u8 c = 0; c < 3; c++)
        {
            if (psgFx[c]) continue;                        /* un efecto usa ese tono */
            u16 w = m[2 * c] | (m[2 * c + 1] << 8);
            PSG_setTone(c, w & 1023); PSG_setEnvelope(c, attPsg(attMusica((w >> 10) & 15), vMus));
        }
        nz = attNoise((attMusica(m[6] >> 4) << 4) | (m[6] & 15), vMus);
    }
#else
    if (sSong) { m = sSong->data + (u32)sPos * 10; if (++sPos >= sSong->frames) sPos = sSong->loopTo; }
    if (m)
        for (u8 c = 0; c < 3; c++)
        {
            const u8* f = m + c * 3;
            u16 fr = f[0] | (f[1] << 8); u8 tl = f[2] & 0x7F; bool retrig = (f[2] & 0x80) != 0;
            const FmPatch* p = &fmPatches[sSong->patch[c]];
            if (tl != 127) tl = tlVolumen(tl > MUSICA_MAS ? tl - MUSICA_MAS : 0, vMus);
            if (tl == 127)
            {
                if (mKeyed[c]) { YM2612_writeReg(0, 0x28, c); mKeyed[c] = FALSE; }
                continue;
            }
            if (fr != mFr[c]) { YM2612_writeReg(0, 0xA4 + c, fr >> 8); YM2612_writeReg(0, 0xA0 + c, fr & 255); mFr[c] = fr; }
            if (tl != mTl[c])
            {
                u16 t2 = p->op[1][1] + tl, t4 = p->op[3][1] + tl;
                YM2612_writeReg(0, 0x40 + 8 + c, t2 > 127 ? 127 : t2); YM2612_writeReg(0, 0x40 + 12 + c, t4 > 127 ? 127 : t4); mTl[c] = tl;
            }
            if (!mKeyed[c] || retrig)
            {
                if (mKeyed[c]) YM2612_writeReg(0, 0x28, c);
                YM2612_writeReg(0, 0x28, 0xF0 | c); mKeyed[c] = TRUE;
            }
        }
    if (m) nz = attNoise(m[9], vMus);
#endif
    // --- efectos (FM + ruido PSG) ---
    for (u8 c = 0; c < 2; c++)
    {
        if (!fmFx[c]) continue;
        const FxAjuste* a = &fxAjustes[fmId[c]];
        const u8* f = fmFx[c]->data + (u32)fxaFuente(fmPos[c], a->dur, fmFx[c]->frames) * 4;
        u16 fr = fxaFm(f[0] | (f[1] << 8), a->tono); u8 tl = f[2];
        const FmPatch* p = &fmPatches[fmPat[c]];
        YM2612_writeReg(1, 0xA4 + c, fr >> 8); YM2612_writeReg(1, 0xA0 + c, fr & 255);
        s16 t2 = p->op[1][1] + tl, t4 = p->op[3][1] + tl;
        if (tl != 127)                  // fxMas puede pasar del TL de la nota: se resta de la suma, como antes del volumen
        {
            s16 v = (s16)tlVolumen(tlVolumen(0, vFx), a->vol) - fxMas[fmPat[c]] - FX_MAS;    // 4 por paso de cada volumen, 127 = mudo
            t2 += v; t4 += v;
        }
        if (vFx == 0 || a->vol == 0) t2 = t4 = 127;           // volumen 0: TL 127 (mudo del todo)
        YM2612_writeReg(1, 0x40 + 8 + c, t2 > 127 ? 127 : t2 < 0 ? 0 : t2); YM2612_writeReg(1, 0x40 + 12 + c, t4 > 127 ? 127 : t4 < 0 ? 0 : t4);
        if (!fmKeyOn[c]) { YM2612_writeReg(0, 0x28, 0xF4 + c); fmKeyOn[c] = TRUE; }
        if (a->ruido && (f[3] >> 4) != 0xF) nz = attNoise(attNoise(ruidoFx(f[3]), a->vol), vFx);
        if (++fmPos[c] >= fxaCuadros(fmFx[c]->frames, a->dur)) { YM2612_writeReg(0, 0x28, 0x04 + c); fmFx[c] = NULL; }
    }
    if (!bus) Z80_releaseBus();
    // --- efectos de tono del PSG (uno por tono) ---
    for (u8 c = 0; c < 3; c++)
    {
        const FxDef* pf = psgFx[c];
        if (!pf) continue;
        const FxAjuste* a = &fxAjustes[psgId[c]];
        if (psgPos[c] < fxaCuadros(pf->frames, a->dur))
        {
            const u8* f = pf->data + (u32)fxaFuente(psgPos[c]++, a->dur, pf->frames) * 4;
            PSG_setTone(c, fxaPsg(f[0] | (f[1] << 8), a->tono)); PSG_setEnvelope(c, attPsg(attPsg(attFx(f[2]), a->vol), vFx));
            if (a->ruido && (f[3] >> 4) != 0xF) nz = attNoise(attNoise(ruidoFx(f[3]), a->vol), vFx);
        }
        else { PSG_setEnvelope(c, 15); psgFx[c] = NULL; }
    }
    PSG_setNoise((nz & 4) ? PSG_NOISE_TYPE_WHITE : PSG_NOISE_TYPE_PERIODIC, nz & 3); PSG_setEnvelope(3, nz >> 4);
}

void soundStop(void)          // solo marca: el YM lo toca únicamente soundTick (HInt)
{
    sSongReq = NULL; sSongStop = TRUE;
    fmQh = fmQt = 0;
    PSG_reset();
}

#define HINT_LINES 48
static volatile u16 sHintAcc = 0;
static u16 sHintRate = 240;      // HInt por segundo: 4 por fotograma (224 / 48) x 60 (NTSC) o 50 (PAL)

HINTERRUPT_CALLBACK hintCb(void)
{
    sHintAcc += 50;                                   // el sonido avanza a 50 Hz: una de cada 4,8 (4 en PAL) HInt
    if (sHintAcc >= sHintRate) { sHintAcc -= sHintRate; soundTick(); }
}

void soundInit(void)
{
    sSong = sSongReq = NULL;                  // SYS_reset no pone a cero las estaticas
    sSongStop = FALSE;
    fmFx[0] = fmFx[1] = NULL;
    fmQh = fmQt = 0;
    for (u8 c = 0; c < 3; c++) { psgFx[c] = NULL; mKeyed[c] = FALSE; mFr[c] = 0xFFFF; mTl[c] = 0xFF; }
    PSG_reset();
    fmInit();
    for (u8 i = 0; i < FXA_NUM; i++) fxaDefecto(&fxAjustes[i], i, fxPatch[i]);     // antes de la HInt
    sHintRate = IS_PAL_SYSTEM ? 200 : 240;
    VDP_setHIntCounter(HINT_LINES - 1);
    SYS_setHIntCallback(hintCb);
    VDP_setHInterrupt(TRUE);
}
