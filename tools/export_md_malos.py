"""Exporta los enemigos de las pantallas y sus gráficos a datos de Mega Drive (md/src/malos_data.c/.h, fuera de git).

De momento solo la piedra que se deshace (TIPO_PIEDRA, Update_Piedra en H Malos.asm); el resto de tipos se exportan como
MALO_NULO (sin actualizar, dibujar ni chocar) hasta que se porten.

- Enemigos por pantalla (Coge_Supersprites): hasta 6 (SPRITE1-6) en el orden de los datos, con Y, X, IDESP, ICAD y el tipo.
  El orden importa: SPRITE1-3 se actualizan en los fotogramas impares de Pas_Interrupcion y SPRITE4-6 en los pares.
- Gráficos: PIEDRA (sprites/piedra.bmp.bin), 6 fotogramas de 6 bytes x 16 líneas de modo 0 con las filas intercaladas como
  los de Abu (la fila 2k va a la línea k y la 2k+1 a la k+8). En la MD: sprite de 24x16 (3x2 tiles en orden de columnas),
  tinta i -> índice i de PAL1 (la 0 es la transparente, como en el original: TABLA_MASCARASH).
- Animaciones: DSPR_PIEDRA (1 entrada) y DSPR_PIEDRA_FIN (26), como índice del fotograma (0-5).

Comprobación: en el emulador, con una piedra de la pantalla 1 activada, cada vez que Imprime_Sprite_Pantalla pinta
SPRITE2 o SPRITE3 la VRAM tiene que ser el fotograma decodificado aquí sobre el fondo de la pantalla.

Uso:  py -3.11 tools/export_md_malos.py
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas
from cpc import LUT
from export_md_room import memoria, PANTALLAS_JUEGO, rgb_de_md, color_md
from export_md_abu import tiles_md
from cpc import HW
from profa_pantallas import pinta_pantalla, w16

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
SRC = os.path.join(RAIZ, 'md', 'src')
PREVIA = os.path.join(RAIZ, 'ref', 'out', 'md_previa')
ANCHO, ALTO, FRAMES = 6, 16, 6                 # PIEDRA: 6 bytes x 16 líneas, 576 bytes
TIPOS = {'TIPO_PIEDRA': 'MALO_PIEDRA'}         # el resto: MALO_NULO


def frame_pens(mem, a, ancho=ANCHO):
    """ancho*16 bytes del original -> 16 x (2*ancho) tintas (filas intercaladas, como Imprime_Sprite_Pantalla)."""
    pens = np.zeros((16, 2 * ancho), np.uint8)
    for r in range(16):
        linea = r // 2 + 8 * (r % 2)
        for b in range(ancho):
            pens[linea, 2 * b:2 * b + 2] = LUT[mem[a + r * ancho + b]]
    return pens


def tiles_md24(pens):
    """16x12 tintas -> 6 tiles (24x16 en la MD) en orden de columnas, como pide el VDP para SPRITE_SIZE(3, 2)."""
    out = []
    for tx in range(3):
        out += tiles_md(np.concatenate([pens[:, 4 * tx:4 * tx + 4], np.zeros((16, 4), np.uint8)], 1))[:16]
    return out


def comprueba(mem0, sym):
    """Activa SPRITE2 de la pantalla 1 y compara cada dibujo de las piedras con el fotograma decodificado."""
    cpc = CPC(SNA, parse_teclas('3600-3610:espacio,4000-4010:3'))
    mem = cpc.m.memory
    bases = {sym['SPRITE1'] + 22: 2, sym['SPRITE1'] + 44: 3}
    piedra, res, pend, fondo = sym['PIEDRA'], [0, 0, set()], {}, []

    def entra(c):
        if c.frame < 4100 or c.m.ix not in bases or 'ret' in pend: return
        if not fondo: fondo.append(pinta_pantalla(bytes(mem[0:0x10000]), sym, 1, objetos=True).pens)
        b = c.m.ix
        sp = c.m.sp
        dspr = mem[b + 7] | mem[b + 8] << 8
        fa = mem[dspr + 2 * mem[b + 10]] | mem[dspr + 2 * mem[b + 10] + 1] << 8
        pend.update(ret=mem[sp] | mem[sp + 1] << 8, sp=sp + 2, x=mem[b + 3], y=mem[b + 5], fa=fa)
        c.parada(pend['ret'], sale)

    def sale(c):
        if 'ret' not in pend or c.m.sp != pend['sp']: return
        c.quita_parada(pend['ret'])
        x, y, fa = pend['x'], pend['y'], pend['fa']
        pens = frame_pens(mem, fa)
        ok = True
        for l in range(16):
            yy = y + l
            if yy >= 128: break
            a = 0xC000 + (yy >> 3) * 64 + (yy & 7) * 0x800 + x
            for b in range(ANCHO):
                for k in range(2):
                    p = pens[l, 2 * b + k]
                    if p and LUT[mem[a + b]][k] != p: ok = False
        res[0] += ok; res[1] += 1; res[2].add((fa - piedra) // 96)
        pend.clear()

    cpc.parada('Imprime_Sprite_Pantalla', entra)
    for _ in range(4100): cpc.run_frame()
    mem[sym['SPRITE1'] + 22 + 18] |= 1 << 5          # CHECK_ACTIVAR en SPRITE2
    for _ in range(160): cpc.run_frame()
    return res


def main():
    mem, sym = memoria()
    piedra = sym['PIEDRA']
    frames = [frame_pens(mem, piedra + 96 * i) for i in range(FRAMES)]
    tiles = []
    for p in frames: tiles += tiles_md24(p)

    def anim(nombre, n):
        a = sym[nombre]
        return [(w16(mem, a + 2 * i) - piedra) // 96 for i in range(n)]
    an_ini, an_fin = anim('DSPR_PIEDRA', 1), anim('DSPR_PIEDRA_FIN', 26)
    assert all(0 <= f < FRAMES for f in an_ini + an_fin)

    tipos = {v: k for k, v in sym.items() if k.startswith('TIPO_')}
    defs, ini, num = [], [0] * 56, [0] * 56
    for n in PANTALLAS_JUEGO:
        p = pinta_pantalla(mem, sym, n)
        assert len(p.malos) <= 6, 'pantalla %d: %d enemigos' % (n, len(p.malos))
        ini[n], num[n] = len(defs), len(p.malos)
        for y, x, idesp, icad, t in p.malos:
            nombre = tipos.get(t, '?')
            cab0, cab1 = mem[t], mem[t + 1]
            defs.append((y, x, idesp, icad, cab0 >> 5, cab0 & 31, cab1 >> 4, (cab1 >> 2) & 3, (cab1 & 3) << 6,
                         TIPOS.get(nombre, 'MALO_NULO'), nombre))
    print('enemigos: %d en %d pantallas; piedras: %s' % (len(defs), sum(1 for x in num if x),
          sorted({n for n in PANTALLAS_JUEGO for d in defs[ini[n]:ini[n] + num[n]] if d[9] == 'MALO_PIEDRA'})))

    # vista previa de los 6 fotogramas
    a = sym['TINTAS_JUEGO']
    pal = [color_md(HW[0x40 | (v & 31)]) for v in mem[a + 1:a + 17]]
    rgb = np.array([rgb_de_md(c) for c in pal], np.uint8)
    previa = np.concatenate([np.repeat(f, 2, axis=1) for f in frames], 1)
    img = rgb[previa]; img[previa == 0] = (40, 40, 40)
    os.makedirs(PREVIA, exist_ok=True)
    Image.fromarray(img).resize((img.shape[1] * 3, img.shape[0] * 3), Image.NEAREST).save(os.path.join(PREVIA, 'piedra.png'))

    iguales, total, vistos = comprueba(mem, sym)
    print('comprobación en el emulador: %d de %d dibujos de las piedras iguales (fotogramas vistos: %s)'
          % (iguales, total, sorted(vistos)))

    with open(os.path.join(SRC, 'malos_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_malos.py: no editar (datos del original, fuera de git)\n')
        f.write('#pragma once\n#include "malos.h"\n\n')
        f.write('#define PIEDRA_FRAMES %d\n#define PIEDRA_TILES_FRAME 6       // 24x16: SPRITE_SIZE(3, 2)\n\n' % FRAMES)
        f.write('extern const MaloDef malos_def[];\n')
        f.write('extern const u8 malos_ini[56], malos_num[56];     // por número de pantalla del original\n')
        f.write('extern const u32 piedra_tiles[PIEDRA_FRAMES * PIEDRA_TILES_FRAME * 8];\n')
        f.write('extern const u8 dspr_piedra[1], dspr_piedra_fin[26];   // fotograma (0-5) de cada paso\n')
    with open(os.path.join(SRC, 'malos_data.c'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_malos.py: no editar (datos del original, fuera de git)\n')
        f.write('#include "malos_data.h"\n\n')
        f.write('// Y, X, IDESP, ICAD, ANCHO, ALTO, SPR, MIRADA, CHECKS, tipo\n')
        f.write('const MaloDef malos_def[] = {\n')
        for d in defs: f.write('    {%d, %d, %d, %d, %d, %d, %d, %d, %d, %s},   // %s\n' % d)
        f.write('    {0, 0, 0, 0, 0, 0, 0, 0, 0, MALO_NULO}\n};\n')
        f.write('const u8 malos_ini[56] = {%s};\n' % ','.join(map(str, ini)))
        f.write('const u8 malos_num[56] = {%s};\n\n' % ','.join(map(str, num)))
        f.write('const u32 piedra_tiles[PIEDRA_FRAMES * PIEDRA_TILES_FRAME * 8] = {\n')
        for i in range(0, len(tiles), 8): f.write('    %s,\n' % ','.join('0x%08X' % w for w in tiles[i:i + 8]))
        f.write('};\n')
        f.write('const u8 dspr_piedra[1] = {%s};\n' % ','.join(map(str, an_ini)))
        f.write('const u8 dspr_piedra_fin[26] = {%s};\n' % ','.join(map(str, an_fin)))
    print('escrito md/src/malos_data.c/.h')


if __name__ == '__main__':
    main()
