"""Sonido del original (Arkos Tracker 1 / AY) -> FM (YM2612) + ruido PSG de la Mega Drive. Genera md/src/sound_data.c/.h
(datos del original: fuera de git).

Como en OPA (OPA_SMS/tools/export_md_sound.py, que se importa sin tocarlo): el reproductor Arkos del original se ejecuta en
Python (OPA_SMS/tools/arkos.py), fotograma a fotograma (50 Hz), y los registros del AY se convierten a flujos ya calculados.
  Música (canción de la partida): 10 bytes por fotograma = 3 canales x (frecuencia FM u16 = bloque<<11 | F-number, TL con
  el bit 7 = volver a disparar la nota) + 1 byte de ruido PSG.
  Efectos (SONIDOS de H Data.asm: canal en los bits 7-6 y nota en los 5-0, instrumento = número de SND_*): 4 bytes por
  fotograma (frecuencia u16, TL, ruido).
  La muerte (FX_PSG) va a un canal de tono del PSG, onda cuadrada como el AY: periodo u16, atenuación, ruido. En FM su
  chirrido de 5,7 kHz distorsionaba.
  Además va reforzada (NO es del original, que dura 0,66 s y se quedaba corta): ver muerte_reforzada.
La música del menú (Pro2-Menu.bin, base detectada sola como en check_arkos.py) va igual, con los mismos parches: unos 38 KB.

Uso:  py -3.11 tools/export_md_sound.py
"""
import os, re, sys
sys.path.insert(0, r'C:\@MIS PROYECTOS\OPA_SMS\tools')
import arkos
import export_md_sound as opa            # el de OPA: fm_freq, music_rows, noise_of, fm_tl (sin entrada de datos al importar)

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FUENTE = os.path.join(RAIZ, 'original', 'Source-English-Spanish', 'Source-English-Spanish')
SRC = os.path.join(RAIZ, 'md', 'src')
NOMBRES = ['salto', 'muerte', 'gota', 'abrir', 'plataforma', 'coger', 'seleccion', 'suelo']
FX_PSG = 255                                   # "parche" de los efectos que van al tono del PSG
FX_PATCH = [0, FX_PSG, 2, 1, 0, 2, 0, 1]       # parche FM de cada efecto (timbres de OPA: 0 lead, 1 grave, 2 campana)
SONG_PATCH = '5,6,4'                           # parches de la música de la partida (como en OPA)


def sonidos():
    """SONIDOS de H Data.asm: (canal, nota) de cada SND_* (el 1.º es SND_SALTO)."""
    src = open(os.path.join(FUENTE, 'H Data.asm'), encoding='latin-1').read()
    cuerpo = src.split('SONIDOS', 1)[1].splitlines()
    res = []
    for linea in cuerpo:
        m = re.match(r'\s*(?:SONIDOS\s+)?DB\s+%(\d+)\s+OR\s+(\d+)', linea, re.I)
        if m: res.append((int(m.group(1), 2) >> 6, int(m.group(2))))
        elif res: break
    return res


def musica(nombre):
    sg = arkos.load(os.path.join(FUENTE, 'musica', nombre))
    p = arkos.Player(sg); p.init_music()
    filas, ini = [], None
    while True:
        r = p.frame()
        if p.song_loops == 1 and ini is None: ini = len(filas)
        if p.song_loops == 2: break
        filas.append((r, list(p.vol)))
        if len(filas) > 20000: raise RuntimeError('la canción no cierra el bucle')
    datos, n = opa.music_rows(filas)
    psg, plegados = musica_psg(filas)
    return datos, n, ini, psg, plegados


def musica_psg(filas):
    """La misma canción para el PSG (SN76489): 7 bytes por fotograma = 3 tonos (periodo en los bits 0-9, atenuación en los
    10-13, u16) + 1 byte de ruido. Los tonos que bajan de 109 Hz no caben en el PSG y suben una octava (opa.tone_of);
    se cuentan los fotogramas-canal así plegados."""
    psg, plegados = bytearray(), 0
    for r, vol in filas:
        for ch in range(3):
            w = opa.tone_of(r, vol, ch)
            psg += bytes((w & 255, w >> 8))
            per = r[2 * ch] | (r[2 * ch + 1] << 8)
            if not (r[7] >> ch) & 1 and vol[ch] > 0 and per > 2 and round(per * opa.RATIO) > 1023: plegados += 1
        psg.append(opa.noise_of(r, vol))
    return psg, plegados


def psg_tono(per, vol):
    """Periodo y volumen del AY (1 MHz, 3 dB por paso) -> PSG (3,58 MHz, 2 dB por paso; 15 = callado)."""
    n = min(1023, max(1, round(per * 3579545 / 2000000)))
    return n, min(14, round((15 - vol) * 1.5)) if vol > 0 else 15


def psg_tono_plegado(per, vol):
    """Como psg_tono, pero lo que baja de 109 Hz (periodo > 1023) sube una octava en vez de recortarse."""
    n = max(1, round(per * 3579545 / 2000000))
    while n > 1023: n = (n + 1) // 2
    return n, min(14, round((15 - vol) * 1.5)) if vol > 0 else 15


def muerte_reforzada(datos):
    """Extra de la MD: el arranque del original (4 fotogramas) y una caída de tono trémula con golpe de ruido, 1,2 s."""
    res = bytearray(datos[:16])
    for i in range(56):
        hz = 700 * 0.967 ** i * (1.0 if i % 4 < 2 else 0.75)
        n = min(1023, round(3579545 / (32 * hz)))
        ruido = (i // 2) << 4 | 4 if i < 16 else 0xF0      # blanco, N/512, apagándose
        res += bytes((n & 255, n >> 8, min(14, round(i // 5 * 1.5)), ruido))
    return res


def efectos():
    sg = arkos.load(os.path.join(FUENTE, 'musica', 'Pro2-FX.bin'))
    res = []
    for i, (ch, nota) in enumerate(sonidos()):
        p = arkos.Player(sg); p.init_sfx(); p.sfx_play(ch, i + 1, 15, nota)
        datos = bytearray(); psg = bytearray(); n = 0
        while p.sfx[ch]['instr'] and n < 600:
            r = p.frame(); vol = list(p.vol); n += 1
            per = r[2 * ch] | (r[2 * ch + 1] << 8)
            tono = not (r[7] >> ch) & 1 and vol[ch] > 0 and per > 7
            fr = opa.fm_freq(per) if tono else (datos[-4] | (datos[-3] << 8) if datos else opa.fm_freq(300))
            tl = opa.fm_tl(vol[ch], 0) if tono else 127
            if FX_PATCH[i] == FX_PSG:
                fr, tl = psg_tono(per, vol[ch] if tono else 0)
            datos += bytes((fr & 255, fr >> 8, tl, opa.noise_of(r, vol)))
            pn, pa = psg_tono_plegado(per, vol[ch]) if tono else (1, 15)       # el mismo efecto para el tono del PSG
            psg += bytes((pn & 255, pn >> 8, pa, opa.noise_of(r, vol)))
        if FX_PATCH[i] == FX_PSG:
            datos = muerte_reforzada(datos); n = len(datos) // 4; psg = datos
        res.append((ch, n, datos, psg))
    return res


def carr(nombre, datos, tipo='u8'):
    return 'const %s %s[%d] = {%s};\n' % (tipo, nombre, len(datos), ','.join(str(b) for b in datos))


def main():
    fx = efectos()
    d, n, ini, psg, plg = musica('Pro2-Ingame.bin')
    print('Pro2-Ingame: %d fotogramas (%.1f s), bucle en %d, %d bytes (PSG: %d bytes, %d tonos subidos una octava)'
          % (n, n / 50, ini, len(d), len(psg), plg))
    dm, nm, inim, psgm, plgm = musica('Pro2-Menu.bin')
    print('Pro2-Menu: %d fotogramas (%.1f s), bucle en %d, %d bytes (PSG: %d bytes, %d tonos subidos una octava)'
          % (nm, nm / 50, inim, len(dm), len(psgm), plgm))
    os.makedirs(os.path.join(RAIZ, 'ref', 'out'), exist_ok=True)
    for nombre, datos in (('ingame', psg), ('menu', psgm)):
        with open(os.path.join(RAIZ, 'ref', 'out', 'psg_%s.bin' % nombre), 'wb') as f: f.write(datos)
    print('efectos (canal, fotogramas):', [(NOMBRES[i], ch, nf) for i, (ch, nf, _, _) in enumerate(fx)])
    with open(os.path.join(SRC, 'sound_data.h'), 'w', encoding='utf-8') as h:
        h.write('// Generado por tools/export_md_sound.py: no editar (datos del original, fuera de git)\n'
                '#ifndef SOUND_DATA_H\n#define SOUND_DATA_H\n#include <genesis.h>\n'
                'typedef struct { const u8* data; u16 frames; u16 loopTo; u8 patch[3]; const u8* psg; } SongDef;   // data: 10 bytes por fotograma (FM); psg: 7 (PSG)\n'
                'typedef struct { const u8* data; u16 frames; u8 ch; } FxDef;                       // 4 bytes por fotograma\n'
                '#define FX_PSG 255\n#define NUM_FX %d\nextern const SongDef song_ingame;\nextern const SongDef song_menu;\nextern const FxDef fxs[NUM_FX];\n'
                'extern const FxDef fxsPsg[NUM_FX];     // los mismos efectos para el tono del PSG: periodo u16, atenuacion, ruido\n'
                'extern const u8 fxPatch[NUM_FX];\n#endif\n' % len(fx))
    with open(os.path.join(SRC, 'sound_data.c'), 'w', encoding='utf-8') as c:
        c.write('// Generado por tools/export_md_sound.py: no editar (datos del original, fuera de git)\n#include "sound_data.h"\n')
        c.write(carr('song_ingame_data', d))
        c.write(carr('song_ingame_psg', psg))
        c.write('const SongDef song_ingame = { song_ingame_data, %d, %d, {%s}, song_ingame_psg };\n' % (n, ini, SONG_PATCH))
        c.write(carr('song_menu_data', dm))
        c.write(carr('song_menu_psg', psgm))
        c.write('const SongDef song_menu = { song_menu_data, %d, %d, {%s}, song_menu_psg };\n' % (nm, inim, SONG_PATCH))
        for i, (ch, nf, dd, pd) in enumerate(fx):
            c.write(carr('fx%d_data' % i, dd)); c.write(carr('fx%d_psg' % i, pd))
        c.write('const u8 fxPatch[NUM_FX] = {%s};\n' % ','.join(map(str, FX_PATCH)))
        c.write('const FxDef fxs[NUM_FX] = {%s};\n' % ','.join('{fx%d_data,%d,%d}' % (i, nf, ch) for i, (ch, nf, _, _) in enumerate(fx)))
        c.write('const FxDef fxsPsg[NUM_FX] = {%s};\n' % ','.join('{fx%d_psg,%d,%d}' % (i, nf, ch) for i, (ch, nf, _, _) in enumerate(fx)))


if __name__ == '__main__':
    main()
