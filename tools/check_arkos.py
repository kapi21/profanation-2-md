"""Comprueba que el reproductor Arkos Tracker en Python de OPA (OPA_SMS/tools/arkos.py, sin tocarlo) reproduce la música
de Profanation 2 igual que el original: compara, fotograma a fotograma, los registros del AY que escribe el juego en el
Z80 emulado (tools/ref_emu.py) con los que calcula arkos.py para la misma canción.

- Menú: los primeros 60 s desde el arranque (suena SNG_MENU).
- Partida: se entra con espacio + 3 (ver ref_emu.py) y se escuchan 40 s desde el fotograma 4100 (suena SNG_INGAME).

Uso:  py -3.11 tools/check_arkos.py
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, r'C:\@MIS PROYECTOS\OPA_SMS\tools')
import arkos
from ref_emu import CPC, RAIZ, parse_teclas

OUT = os.path.join(RAIZ, 'ref', 'out')
SRC = os.path.join(RAIZ, 'original', 'Source-English-Spanish', 'Source-English-Spanish', 'musica')
JUGAR = '3600-3610:espacio,4000-4010:3'


def graba(teclas, desde, hasta):
    cpc = CPC(os.path.join(OUT, 'profa2_en.sna'), parse_teclas(teclas))
    regs = []
    for f in range(hasta):
        cpc.run_frame()
        if f >= desde: regs.append(tuple(cpc.ay[:11]))
    return cpc, regs


def compara(cpc, juego, nombre, fich):
    song = arkos.Song(open(os.path.join(SRC, fich), 'rb').read(), base=cpc.sym[nombre])
    auto = arkos.Song(song.d).base
    pl = arkos.Player(song); pl.init_music()
    py = [tuple(pl.frame()[:11]) for _ in range(len(juego) + 4000)]
    sonando = [i for i, r in enumerate(juego) if any(r[8:11])]
    a0 = sonando[0] if sonando else 0
    mejor = (0, 0)
    for off in range(-a0, 3000):          # la canción puede ir ya avanzada: se busca el mejor desfase
        n = sum(1 for i in range(a0, len(juego), 7) if 0 <= i + off < len(py) and juego[i] == py[i + off])
        if n > mejor[0]: mejor = (n, off)
    off = mejor[1]
    iguales = sum(1 for i in range(a0, len(juego)) if 0 <= i + off < len(py) and juego[i] == py[i + off])
    distintos = [0] * 11
    for i in range(a0, len(juego)):
        if 0 <= i + off < len(py) and juego[i] != py[i + off]:
            for r in range(11): distintos[r] += juego[i][r] != py[i + off][r]
    print('%s: base %04X (detectada %04X), %d de %d fotogramas iguales (desfase %d); fallos por registro %s'
          % (nombre, cpc.sym[nombre], auto, iguales, len(juego) - a0, off, distintos))


def main():
    cpc, juego = graba('', 0, 3000)
    compara(cpc, juego, 'SNG_MENU', 'Pro2-Menu.bin')
    cpc, juego = graba(JUGAR, 4100, 6100)
    compara(cpc, juego, 'SNG_INGAME', 'Pro2-Ingame.bin')


if __name__ == '__main__':
    main()
