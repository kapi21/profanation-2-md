"""Traza de referencia de las piedras que se deshacen (TIPO_PIEDRA, Update_Piedra en H Malos.asm), en el original.

Pantalla 1 al empezar la partida: SPRITE2 y SPRITE3 son las dos piedras. En el fotograma T0 se activa una (CHECK_ACTIVAR,
lo que hace rectangles_collide cuando Abu la toca) y se graba, al final de cada fotograma: Pas_Interrupcion, los campos
de la piedra (X, Y, SPR, SPR_A, DESP, CAD, CHECKS, fotograma de DSPR) y los 128 bytes de MAPA_DUREZAS.

Uso:  py -3.11 tools/trace_piedra.py [2|3]      (por defecto, SPRITE2)
Salida: ref/out/trazas/piedra<n>.txt (fuera de git): una línea por fotograma.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
OUT = os.path.join(RAIZ, 'ref', 'out', 'trazas')
JUGAR = '3600-3610:espacio,4000-4010:3'
T0 = 4100                       # la pantalla 1 se pinta en el 4019
FOTOGRAMAS = 200
# H Constantes.asm: _X 3, _Y 5, _DSPR 7, _SPR 9, _SPR_A 10, _DESP 17, _CHECKS 18, _CAD 21; LONG_SPRITES 22
X, Y, DSPR, SPR, SPR_A, DESP, CHECKS, CAD = 3, 5, 7, 9, 10, 17, 18, 21
CHECK_ACTIVAR = 5


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 2
    cpc = CPC(SNA, parse_teclas(JUGAR))
    sym = cpc.sym
    base = sym['SPRITE1'] + 22 * (n - 1)
    mem = cpc.m.memory
    for _ in range(T0): cpc.run_frame()
    assert mem[sym['PANTALLA_ACTUAL']] == 1, 'no está en la pantalla 1'
    mem[base + CHECKS] |= 1 << CHECK_ACTIVAR
    os.makedirs(OUT, exist_ok=True)
    ini = sym['DSPR_PIEDRA_FIN']
    with open(os.path.join(OUT, 'piedra%d.txt' % n), 'w') as f:
        f.write('# fotograma pas x y spr spr_a desp cad checks dspr(0=DSPR_PIEDRA,1=DSPR_PIEDRA_FIN) durezas[128]\n')
        for k in range(FOTOGRAMAS):
            cpc.run_frame()
            d = mem[base + DSPR] | mem[base + DSPR + 1] << 8
            dur = ' '.join(str(b) for b in mem[sym['MAPA_DUREZAS']:sym['MAPA_DUREZAS'] + 128])
            f.write('%d %d %d %d %d %d %d %d %d %d %s\n' % (
                k, mem[sym['PAS_INTERRUPCION']], mem[base + X], mem[base + Y], mem[base + SPR], mem[base + SPR_A],
                mem[base + DESP], mem[base + CAD], mem[base + CHECKS], 1 if d == ini else 0, dur))
    print('escrito ref/out/trazas/piedra%d.txt' % n)


if __name__ == '__main__':
    main()
