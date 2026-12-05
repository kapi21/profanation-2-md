"""Comprueba que el reproductor Arkos Tracker en Python de OPA (OPA_SMS/tools/arkos.py, sin tocarlo) reproduce la música
de Profanation 2 igual que el original: compara, fotograma a fotograma, los registros del AY que escribe el juego en el
Z80 emulado (tools/ref_emu.py) con los que calcula arkos.py para la misma canción.

Uso:  py -3.11 tools/check_arkos.py [segundos]
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, r'C:\@MIS PROYECTOS\OPA_SMS\tools')
import arkos
from ref_emu import CPC, RAIZ

OUT = os.path.join(RAIZ, 'ref', 'out')
SRC = os.path.join(RAIZ, 'original', 'Source-English-Spanish', 'Source-English-Spanish', 'musica')


def simbolos(path):
    d = {}
    for l in open(path, encoding='latin-1'):
        p = l.split()
        if len(p) >= 2: d[p[0].upper()] = int(p[1].lstrip('#'), 16)
    return d


def main():
    secs = float(sys.argv[1]) if len(sys.argv) > 1 else 60
    sym = simbolos(os.path.join(OUT, 'profa2_en.sym'))
    # registros del AY tal como quedan al final de cada fotograma en el juego
    cpc = CPC(os.path.join(OUT, 'profa2_en.sna'))
    juego = []
    for _ in range(int(secs * 50)):
        cpc.run_frame()
        juego.append(tuple(cpc.ay[:11]))
    sonando = [i for i, r in enumerate(juego) if any(r[8:11])]
    print('fotogramas con volumen en el juego: %d de %d (primero %s)' % (len(sonando), len(juego), sonando[:1]))
    for nombre, fich in (('SNG_MENU', 'Pro2-Menu.bin'), ('SNG_INGAME', 'Pro2-Ingame.bin')):
        song = arkos.Song(open(os.path.join(SRC, fich), 'rb').read(), base=sym[nombre])
        auto = arkos.Song(song.d).base
        pl = arkos.Player(song); pl.init_music()
        py = [tuple(pl.frame()[:11]) for _ in range(len(juego) + 500)]
        # mejor desfase: el que más fotogramas iguales da en el tramo con sonido
        mejor = (0, 0)
        if sonando:
            a0 = sonando[0]
            for off in range(-a0, 500):
                n = sum(1 for i in range(a0, len(juego)) if 0 <= i + off < len(py) and juego[i] == py[i + off])
                if n > mejor[0]: mejor = (n, off)
        tramo = len(juego) - (sonando[0] if sonando else 0)
        print('%s: base %04X (detectada %04X), %d de %d fotogramas iguales (desfase %d)'
              % (nombre, sym[nombre], auto, mejor[0], tramo, mejor[1]))


if __name__ == '__main__':
    main()
