"""Sonido del original (Arkos Tracker 1 / AY) -> FM (YM2612) + ruido PSG de la Mega Drive. Genera md/src/sound_data.c/.h
(datos del original: fuera de git).

Como en OPA (OPA_SMS/tools/export_md_sound.py, que se importa sin tocarlo): el reproductor Arkos del original se ejecuta en
Python (OPA_SMS/tools/arkos.py), fotograma a fotograma (50 Hz), y los registros del AY se convierten a flujos ya calculados.
  Música (canción de la partida): 10 bytes por fotograma = 3 canales x (frecuencia FM u16 = bloque<<11 | F-number, TL con
  el bit 7 = volver a disparar la nota) + 1 byte de ruido PSG.
  Efectos (SONIDOS de H Data.asm: canal en los bits 7-6 y nota en los 5-0, instrumento = número de SND_*): 4 bytes por
  fotograma (frecuencia u16, TL, ruido).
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
FX_PATCH = [0, 1, 2, 1, 0, 2, 0, 1]            # parche FM de cada efecto (timbres de OPA: 0 lead, 1 grave, 2 campana)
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
    return datos, n, ini


def efectos():
    sg = arkos.load(os.path.join(FUENTE, 'musica', 'Pro2-FX.bin'))
    res = []
    for i, (ch, nota) in enumerate(sonidos()):
        p = arkos.Player(sg); p.init_sfx(); p.sfx_play(ch, i + 1, 15, nota)
        datos = bytearray(); n = 0
        while p.sfx[ch]['instr'] and n < 600:
            r = p.frame(); vol = list(p.vol); n += 1
            per = r[2 * ch] | (r[2 * ch + 1] << 8)
            tono = not (r[7] >> ch) & 1 and vol[ch] > 0 and per > 7
            fr = opa.fm_freq(per) if tono else (datos[-4] | (datos[-3] << 8) if datos else opa.fm_freq(300))
            tl = opa.fm_tl(vol[ch], 0) if tono else 127
            datos += bytes((fr & 255, fr >> 8, tl, opa.noise_of(r, vol)))
        res.append((ch, n, datos))
    return res


def carr(nombre, datos, tipo='u8'):
    return 'const %s %s[%d] = {%s};\n' % (tipo, nombre, len(datos), ','.join(str(b) for b in datos))


def main():
    fx = efectos()
    d, n, ini = musica('Pro2-Ingame.bin')
    print('Pro2-Ingame: %d fotogramas (%.1f s), bucle en %d, %d bytes' % (n, n / 50, ini, len(d)))
    dm, nm, inim = musica('Pro2-Menu.bin')
    print('Pro2-Menu: %d fotogramas (%.1f s), bucle en %d, %d bytes' % (nm, nm / 50, inim, len(dm)))
    print('efectos (canal, fotogramas):', [(NOMBRES[i], ch, nf) for i, (ch, nf, _) in enumerate(fx)])
    with open(os.path.join(SRC, 'sound_data.h'), 'w', encoding='utf-8') as h:
        h.write('// Generado por tools/export_md_sound.py: no editar (datos del original, fuera de git)\n'
                '#ifndef SOUND_DATA_H\n#define SOUND_DATA_H\n#include <genesis.h>\n'
                'typedef struct { const u8* data; u16 frames; u16 loopTo; u8 patch[3]; } SongDef;   // 10 bytes por fotograma\n'
                'typedef struct { const u8* data; u16 frames; u8 ch; } FxDef;                       // 4 bytes por fotograma\n'
                '#define NUM_FX %d\nextern const SongDef song_ingame;\nextern const SongDef song_menu;\nextern const FxDef fxs[NUM_FX];\n'
                'extern const u8 fxPatch[NUM_FX];\n#endif\n' % len(fx))
    with open(os.path.join(SRC, 'sound_data.c'), 'w', encoding='utf-8') as c:
        c.write('// Generado por tools/export_md_sound.py: no editar (datos del original, fuera de git)\n#include "sound_data.h"\n')
        c.write(carr('song_ingame_data', d))
        c.write('const SongDef song_ingame = { song_ingame_data, %d, %d, {%s} };\n' % (n, ini, SONG_PATCH))
        c.write(carr('song_menu_data', dm))
        c.write('const SongDef song_menu = { song_menu_data, %d, %d, {%s} };\n' % (nm, inim, SONG_PATCH))
        for i, (ch, nf, dd) in enumerate(fx): c.write(carr('fx%d_data' % i, dd))
        c.write('const u8 fxPatch[NUM_FX] = {%s};\n' % ','.join(map(str, FX_PATCH)))
        c.write('const FxDef fxs[NUM_FX] = {%s};\n' % ','.join('{fx%d_data,%d,%d}' % (i, nf, ch) for i, (ch, nf, _) in enumerate(fx)))


if __name__ == '__main__':
    main()
