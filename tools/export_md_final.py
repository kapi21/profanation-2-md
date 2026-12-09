"""Exporta los sprites PHANTIS y CAMELOT del final (H Binarios.asm) a md/src/final_data.c/.h (fuera de git).

Cada figura son 4 frames de 64 bytes (DSPR_* en H Data.asm), colocados en 2x2 como Pinta_Camelot_Phantis
(H Statics.asm): (1C,58), (1C+4,58), (1C,68), (1C+4,68). Misma conversion que export_md_abu.py.

Uso:  py -3.11 tools/export_md_final.py
"""
import os, sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from export_md_room import memoria
from export_md_abu import frame_pens, tiles_md

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(RAIZ, 'md', 'src')
PREVIA = os.path.join(RAIZ, 'ref', 'out', 'md_previa')
FIGURAS = ('PHANTIS', 'CAMELOT')


def main():
    mem, sym = memoria()
    os.makedirs(PREVIA, exist_ok=True)
    tiles, offs = [], {}
    for nombre in FIGURAS:
        a = sym[nombre]
        offs[nombre] = len(tiles) // 8
        big = np.zeros((32, 32), np.uint8)
        for i in range(4):
            pens = frame_pens(mem, a + i * 64)
            t = tiles_md(pens)
            assert len(t) == 32, len(t)
            tiles.extend(t)
            ox, oy = (i & 1) * 16, (i >> 1) * 16
            big[oy:oy + 16, ox:ox + 16] = np.repeat(pens, 2, axis=1)
        Image.fromarray((big * 15).astype(np.uint8)).resize((128, 128), Image.NEAREST).save(
            os.path.join(PREVIA, '%s.png' % nombre.lower()))
        print('%s: tile base %d' % (nombre, offs[nombre]))

    ntiles = len(tiles) // 8
    assert offs['PHANTIS'] == 0 and offs['CAMELOT'] == 16 and ntiles == 32

    with open(os.path.join(SRC, 'final_data.h'), 'w', encoding='utf-8') as h:
        h.write('// Generado por tools/export_md_final.py: no editar (graficos del original, fuera de git)\n')
        h.write('#pragma once\n#include <genesis.h>\n\n')
        h.write('#define FINAL_FIG_TILES 16\n')
        h.write('#define FINAL_PHANTIS_TILE 0\n')
        h.write('#define FINAL_CAMELOT_TILE 16\n')
        h.write('#define FINAL_TILE_COUNT %d\n\n' % ntiles)
        h.write('extern const u32 final_tiles[FINAL_TILE_COUNT * 8];\n')
    with open(os.path.join(SRC, 'final_data.c'), 'w', encoding='utf-8') as c:
        c.write('// Generado por tools/export_md_final.py: no editar (graficos del original, fuera de git)\n')
        c.write('#include "final_data.h"\n\n')
        c.write('const u32 final_tiles[FINAL_TILE_COUNT * 8] = {\n')
        for i in range(ntiles):
            w = tiles[i * 8:(i + 1) * 8]
            c.write('    %s,\n' % ', '.join('0x%08X' % x for x in w))
        c.write('};\n')
    print('escrito md/src/final_data.c/.h (%d tiles)' % ntiles)


if __name__ == '__main__':
    main()
