"""Compara el port de Pinta_Pantalla (tools/profa_pantallas.py) con el original en el Z80 emulado, pantalla a pantalla.

Para cada pantalla n: arranca la partida en el emulador, cambia A por n al entrar en Pinta_Pantalla y, al llegar a
fin_stiles_pp (supertiles pintados, aún sin objetos ni sprites), compara la VRAM #C000 (128x128 pixeles de modo 0) y los
128 bytes de MAPA_DUREZAS con lo que calcula el port.

Uso:  py -3.11 tools/check_pantallas.py [--objetos] [n ...]      (sin números: todas las de MAPA_PANTALLAS)
--objetos: compara en espera_CFP_pp, con los constructores de los objetos ejecutados (TABLA_OBJETOS de la memoria).
Deja en ref/out/pantallas/ una imagen por pantalla con fallos (original | port | diferencias en rojo).
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas
from cpc import LUT, HW
from profa_pantallas import pinta_pantalla, NUMERO_OBJETOS

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
OUT = os.path.join(RAIZ, 'ref', 'out', 'pantallas')
JUGAR = '3600-3610:espacio,4000-4010:3'


def vram_pens(mem):
    img = np.zeros((128, 128), np.uint8)
    for y in range(128):
        a = 0xC000 + (y & 7) * 0x800 + (y >> 3) * 64
        img[y] = LUT[np.frombuffer(bytes(mem[a:a + 64]), np.uint8)].reshape(-1)
    return img


def captura(n, parada='fin_stiles_pp'):
    """(memoria en fin_stiles_pp, vram en pens, durezas, tintas) del original para la pantalla n."""
    cpc = CPC(SNA, parse_teclas(JUGAR))
    res = {}

    def entra(c):
        if c.frame >= 4000 and 'forzada' not in res:
            res['forzada'] = c.m.a; c.m.a = n

    def fin(c):
        if 'forzada' in res and 'vram' not in res:
            mem = bytes(c.m.memory[0:0x10000])
            res['mem'] = mem
            res['vram'] = vram_pens(mem)
            res['dur'] = mem[c.sym['MAPA_DUREZAS']:c.sym['MAPA_DUREZAS'] + 128]
    cpc.parada('pinta_pantalla', entra)
    cpc.parada(parada, fin)
    for _ in range(4100):
        cpc.run_frame()
        if 'vram' in res: break
    res['sym'] = cpc.sym
    return res


def main():
    os.makedirs(OUT, exist_ok=True)
    base = CPC(SNA)
    for _ in range(50): base.run_frame()                  # tablas generadas por el arranque
    sym = base.sym
    args = sys.argv[1:]
    objetos = '--objetos' in args
    args = [x for x in args if x != '--objetos']
    if args:
        lista = [int(x) for x in args]
    else:
        lista = [n for n in range(1, 56)]
    pal = np.array([HW[0x40 | i] for i in range(32)], np.uint8)
    ok = 0
    for n in lista:
        r = captura(n, 'espera_cfp_pp' if objetos else 'fin_stiles_pp')
        if 'vram' not in r:
            print('%2d: no se llegó a pintar' % n); continue
        try:
            if objetos:
                t = sym['TABLA_OBJETOS']
                p = pinta_pantalla(r['mem'], sym, n, objetos=True, estados=list(r['mem'][t:t + NUMERO_OBJETOS]))
            else:
                p = pinta_pantalla(r['mem'], sym, n)
        except Exception as e:
            print('%2d: el port falla: %s' % (n, e)); continue
        dif = (p.pens != r['vram'])
        dur = sum(1 for a, b in zip(p.durezas, r['dur']) if a != b)
        if not dif.any() and dur == 0:
            ok += 1; print('%2d: OK  nav=%s' % (n, p.nav)); continue
        print('%2d: %d pixeles distintos, %d bytes de durezas distintos' % (n, int(dif.sum()), dur))
        tintas = np.array([HW[0x54 + 0]] * 0 + [(i * 16, i * 16, i * 16) for i in range(16)], np.uint8)
        a, b = tintas[r['vram']], tintas[p.pens]
        d = np.zeros_like(a); d[dif] = (255, 0, 0)
        img = np.concatenate([a, np.full((128, 4, 3), 80, np.uint8), b, np.full((128, 4, 3), 80, np.uint8), d], 1)
        Image.fromarray(img).resize((img.shape[1] * 3, 128 * 3), Image.NEAREST).save(os.path.join(OUT, 'p%02d.png' % n))
    print('iguales: %d de %d' % (ok, len(lista)))


if __name__ == '__main__':
    main()
