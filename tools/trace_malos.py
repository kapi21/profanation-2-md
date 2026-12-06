"""Traza de referencia de los enemigos (SPRITE1-6) de una pantalla en el original.

Arranca la partida, fuerza la pantalla n (como check_pantallas.py) y, al salir de Pinta_Pantalla (salir_pp, al principio
de un fotograma, sin ninguna actualización de ese fotograma), deja a Abu parado (se quita BIT_UPD de SPRITE0_INT: ni se
mueve ni choca) para que los enemigos sigan su ciclo sin interferencias. Graba el estado de SPRITE1-6 en ese punto (línea
k = -1) y al final de cada fotograma.

Uso:  py -3.11 tools/trace_malos.py n [n ...] [-f fotogramas]      (por defecto 600)
Salida: ref/out/trazas/malos_sala<n>.txt (fuera de git): una línea por fotograma:
    k pas  y seis grupos de  x y spr spr_a desp cad mirada checks idesp  (SPRITE1..6)
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
OUT = os.path.join(RAIZ, 'ref', 'out', 'trazas')
JUGAR = '3600-3610:espacio,4000-4010:3'
# H Constantes.asm: _X 3, _Y 5, _SPR 9, _SPR_A 10, _MIRADA 15, _IDESP 16, _DESP 17, _CHECKS 18, _CAD 21; LONG_SPRITES 22
X, Y, SPR, SPR_A, MIRADA, IDESP, DESP, CHECKS, CAD = 3, 5, 9, 10, 15, 16, 17, 18, 21
BIT_UPD = 0x08


def traza(n, fotogramas):
    cpc = CPC(SNA, parse_teclas(JUGAR))
    sym, mem = cpc.sym, cpc.m.memory
    res = {}

    def entra(c):
        if c.frame >= 4000 and 'forzada' not in res:
            res['forzada'] = c.frame
            c.m.a = n
    cpc.parada('pinta_pantalla', entra)
    while 'forzada' not in res and cpc.frame < 4200: cpc.run_frame()
    assert 'forzada' in res, 'no se llegó a Pinta_Pantalla'
    cpc.quita_parada('pinta_pantalla')
    base = sym['SPRITE1']

    def linea(k):
        lin = [k, mem[sym['PAS_INTERRUPCION']]]
        for i in range(6):
            b = base + 22 * i
            lin += [mem[b + X], mem[b + Y], mem[b + SPR], mem[b + SPR_A], mem[b + DESP], mem[b + CAD],
                    mem[b + MIRADA], mem[b + CHECKS], mem[b + IDESP]]
        return ' '.join(map(str, lin)) + chr(10)

    def sale(c):
        if 'ini' not in res:
            mem[sym['SPRITE0_INT']] &= ~BIT_UPD & 0xFF
            res['ini'] = linea(-1)
    cpc.parada('salir_pp', sale)
    while 'ini' not in res and cpc.frame < 4600: cpc.run_frame()
    assert 'ini' in res, 'no se llegó a salir_pp'
    cpc.quita_parada('salir_pp')
    os.makedirs(OUT, exist_ok=True)
    ruta = os.path.join(OUT, 'malos_sala%d.txt' % n)
    with open(ruta, 'w') as f:
        f.write('# sala %d: k pas, y por SPRITE1..6: x y spr spr_a desp cad mirada checks idesp\n' % n)
        f.write(res['ini'])
        for k in range(fotogramas):
            mem[sym['SPRITE0_INT']] &= ~BIT_UPD & 0xFF
            cpc.run_frame()
            assert mem[sym['PANTALLA_ACTUAL']] == n, 'cambió de pantalla en el fotograma %d' % k
            f.write(linea(k))
    print('escrito', os.path.relpath(ruta, RAIZ))


def main():
    args = sys.argv[1:]
    fot = 600
    if '-f' in args:
        i = args.index('-f'); fot = int(args[i + 1]); del args[i:i + 2]
    for n in args: traza(int(n), fot)


if __name__ == '__main__':
    main()
