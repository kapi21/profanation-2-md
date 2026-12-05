"""Exporta los frames de Abu (el prota) y las paletas del juego a datos de Mega Drive (md/src/abu_data.c/.h, fuera de git).

- Frames: los que usan las animaciones DSPR_PROTA_* (tabla de punteros por frame, H Data.asm), leídos de la memoria del
  original. Cada frame son 4 bytes x 16 líneas de modo 0 (64 bytes) con las filas intercaladas: Imprime_Sprite_Pantalla
  pinta la fila 2k en la línea k y la 2k+1 en la línea k+8 (salta 64 bytes = una fila de caracteres, y luego #800).
  Los de la izquierda están OFFSET_SPRITES más allá (INICIO_SPRITES_IZQ - INICIO_SPRITES_DER).
- En la MD: sprite de 16x16 (cada píxel de modo 0 doble de ancho), 4 tiles en orden de columnas (el del VDP).
  Tinta i -> índice i de PAL1, sin el cambio 0/15 de los tiles del fondo: la tinta 0 es la transparente del original
  (TABLA_MASCARASH) y el índice 0 es el transparente de la MD.
- Paletas (PAL0 = fondo, con el cambio 0/15; PAL1 = sprites): TINTAS_BLANCO (muerte), TINTAS_NEGRO, TINTAS_JUEGO4..1
  (fadein) y TINTAS_JUEGO.

Comprobación: en el emulador, al volver de Imprime_Sprite_Pantalla con IX = SPRITE0, la VRAM del sprite tiene que ser el
frame decodificado aquí pintado con máscara sobre el fondo de la pantalla (port de Pinta_Pantalla).

Uso:  py -3.11 tools/export_md_abu.py
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas
from cpc import HW, LUT
from export_md_room import color_md, rgb_de_md, TINTA_A_MD, memoria
from profa_pantallas import pinta_pantalla

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
SRC = os.path.join(RAIZ, 'md', 'src')
PREVIA = os.path.join(RAIZ, 'ref', 'out', 'md_previa')
# animaciones en el orden del enum DSPR_* de md/src/prota.h, con su _SPR (último frame) de prota.c
ANIMS = [('REPOSO', 47), ('ANDAR', 7), ('CAYENDO', 0), ('AGACHAR', 3), ('SALTAR', 12), ('SALTAR_CORTO', 7),
         ('SALTAR_VL', 22), ('SALTAR_CVL', 19)]
PALETAS = ['TINTAS_BLANCO', 'TINTAS_NEGRO', 'TINTAS_JUEGO4', 'TINTAS_JUEGO3', 'TINTAS_JUEGO2', 'TINTAS_JUEGO1',
           'TINTAS_JUEGO']


def frame_pens(mem, a):
    """64 bytes del original -> 16x8 tintas (fila de pantalla, píxel de modo 0)."""
    pens = np.zeros((16, 8), np.uint8)
    for r in range(16):
        linea = r // 2 + 8 * (r % 2)
        for b in range(4):
            pens[linea, 2 * b:2 * b + 2] = LUT[mem[a + r * 4 + b]]
    return pens


def tiles_md(pens):
    """16x8 tintas -> 4 tiles de 8 palabras, en orden de columnas (arriba-izq, abajo-izq, arriba-der, abajo-der)."""
    px = np.repeat(pens, 2, axis=1)            # 16x16
    out = []
    for tx in range(2):
        for ty in range(2):
            for fila in px[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]:
                v = 0
                for p in fila: v = (v << 4) | int(p)
                out.append(v)
    return out


def comprueba(frames_dir):
    """Compara la VRAM tras Imprime_Sprite_Pantalla con el frame decodificado sobre el fondo. Devuelve (iguales, total)."""
    cpc = CPC(SNA, parse_teclas('3600-3610:espacio,4000-4010:3,4100-4130:derecha,4150-4152:arriba,4200-4240:izquierda,'
                                '4260-4262:abajo,4300-4330:derecha'))
    sym, mem = cpc.sym, cpc.m.memory
    s0, pend, res, fondo = sym['SPRITE0'], {}, [0, 0, set()], []

    def entra(c):
        if c.frame < 4100 or c.m.ix != s0 or 'ret' in pend: return
        if not fondo:       # con el juego ya arrancado (MAPA_PANTALLAS y las tramas se generan al empezar)
            fondo.append(pinta_pantalla(bytes(mem[0:0x10000]), sym, 1).pens)
        sp = c.m.sp
        ret = mem[sp] | mem[sp + 1] << 8
        x, y, spr_a, mir = mem[s0 + 3], mem[s0 + 5], mem[s0 + 10], mem[s0 + 15]
        dspr = mem[s0 + 7] | mem[s0 + 8] << 8
        fa = mem[dspr + 2 * spr_a] | mem[dspr + 2 * spr_a + 1] << 8
        if mir and mir != 3: fa += frames_dir
        pend.update(ret=ret, sp=sp + 2, x=x, y=y, fa=fa)
        c.parada(ret, sale)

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
            for b in range(4):
                for k in range(2):
                    p = pens[l, 2 * b + k]
                    esperado = p if p else fondo[0][yy, 2 * (x + b) + k]
                    if LUT[mem[a + b]][k] != esperado: ok = False
        res[0] += ok; res[1] += 1; res[2].add(fa)
        pend.clear()

    cpc.parada('Imprime_Sprite_Pantalla', entra)
    for _ in range(4340): cpc.run_frame()
    return res


def main():
    mem, sym = memoria()
    izq = sym['INICIO_SPRITES_IZQ'] - sym['INICIO_SPRITES_DER']
    anims = []
    for nombre, spr in ANIMS:
        a = sym['DSPR_PROTA_' + nombre]
        anims.append([mem[a + 2 * i] | mem[a + 2 * i + 1] << 8 for i in range(spr + 1)])
    frames = sorted({f for an in anims for f in an})
    print('%d frames distintos (x2 lados), %d entradas de animación' % (len(frames), sum(len(a) for a in anims)))

    tiles = []
    previa = np.zeros((32, 16 * len(frames)), np.uint8)
    for lado in range(2):
        for i, f in enumerate(frames):
            pens = frame_pens(mem, f + (izq if lado else 0))
            tiles += tiles_md(pens)
            previa[lado * 16:lado * 16 + 16, i * 16:i * 16 + 16] = np.repeat(pens, 2, axis=1)

    pal0, pal1 = [], []
    for n in PALETAS:
        a = sym[n.upper()]
        tintas = [0x40 | (v & 31) for v in mem[a + 1:a + 17]]
        pal0.append([color_md(HW[tintas[TINTA_A_MD[i]]]) for i in range(16)])
        pal1.append([color_md(HW[t]) for t in tintas])
    rgb = np.array([rgb_de_md(c) for c in pal1[-1]], np.uint8)
    img = rgb[previa]
    img[previa == 0] = (40, 40, 40)
    os.makedirs(PREVIA, exist_ok=True)
    Image.fromarray(img).resize((img.shape[1] * 3, img.shape[0] * 3), Image.NEAREST).save(os.path.join(PREVIA, 'abu.png'))

    iguales, total, vistos = comprueba(izq)
    print('comprobación en el emulador: %d de %d dibujos de Abu iguales (%d frames distintos vistos)'
          % (iguales, total, len(vistos)))

    nf = len(frames)
    with open(os.path.join(SRC, 'abu_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_abu.py: no editar (datos del original, fuera de git)\n')
        f.write('#pragma once\n#include <genesis.h>\n\n')
        f.write('#define ABU_FRAMES %d                    // por lado; los de la izquierda van detrás\n' % nf)
        f.write('extern const u32 abu_tiles[ABU_FRAMES * 2 * 4 * 8];   // 4 tiles por frame, en orden de columnas\n')
        f.write('extern const u8 *const abu_anim[%d];          // por animación (DSPR_*), frame de cada _SPR_A\n' % len(ANIMS))
        f.write('#define PAL_BLANCO 0\n#define PAL_NEGRO 1\n#define PAL_JUEGO 6   // 2..5 = TINTAS_JUEGO4..1 (fadein)\n')
        f.write('extern const u16 pal_fondo[%d][16];           // PAL0: tintas con el cambio 0/15 (export_md_room.py)\n' % len(PALETAS))
        f.write('extern const u16 pal_sprites[%d][16];         // PAL1: tinta i = índice i (0 transparente)\n' % len(PALETAS))
    with open(os.path.join(SRC, 'abu_data.c'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_abu.py: no editar (datos del original, fuera de git)\n')
        f.write('#include "abu_data.h"\n\n')
        f.write('const u32 abu_tiles[ABU_FRAMES * 2 * 4 * 8] = {\n')
        for i in range(0, len(tiles), 8): f.write('    %s,\n' % ','.join('0x%08X' % w for w in tiles[i:i + 8]))
        f.write('};\n\n')
        for (nombre, _), an in zip(ANIMS, anims):
            f.write('static const u8 anim_%s[] = {%s};\n' % (nombre.lower(), ','.join(str(frames.index(x)) for x in an)))
        f.write('const u8 *const abu_anim[%d] = {%s};\n\n' % (len(ANIMS), ', '.join('anim_' + n.lower() for n, _ in ANIMS)))
        for nom, pal in (('pal_fondo', pal0), ('pal_sprites', pal1)):
            f.write('const u16 %s[%d][16] = {\n' % (nom, len(PALETAS)))
            for n, p in zip(PALETAS, pal): f.write('    {%s},   // %s\n' % (','.join('0x%03X' % c for c in p), n))
            f.write('};\n')
    print('escrito md/src/abu_data.c/.h; vista previa ref/out/md_previa/abu.png')


if __name__ == '__main__':
    main()
