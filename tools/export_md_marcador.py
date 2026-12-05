"""Exporta el marcador de Profanation 2 a datos de Mega Drive (md/src/marcador_data.c/.h, fuera de git).

El marcador del original es una imagen de 128x64 píxeles de modo 0 en #4000 (la zona 'marcador' del emulador: el logo, el
icono de Abu, el rollo de papiro para los objetos...) sobre la que el juego escribe tiles: las vidas, en la casilla
(fila 1, columna 5) con el tile `vidas + CORRECTOR_NUMEROS` del juego de tiles 2 (imprime_vidas, H Marcador.asm).
Doblado de ancho son 256x64: 32x8 tiles de MD exactos (la casilla del original, 2 bytes x 8 líneas, es un tile de MD).

- Los 10 primeros tiles exportados son los dígitos 0-9 (tile n = dígito n); el mapa lleva el de las 9 vidas en su casilla
  (main.c lo cambia con las vidas). Mismo cambio de tintas 0/15 que el fondo (ver export_md_room.py).
- Letras de la tipografía del juego (juego de tiles 2, tile = código - 14, `CORRECTOR_TEXTO` de Imprime_Texto) para el
  indicador de modo («MODO CPC» / «MODO MD») y el del modo desarrollo («DEV», «PANT nn»): las de LETRAS y el espacio
  (tile 147). `marcador_letras` da su índice; los LETRA_x de marcador_data.h, su posición.
- Paleta propia (PAL2): las tintas del marcador del original (Cambia_Tintas_Marcador recibe TINTAS_JUEGO al empezar y no
  se vuelve a tocar: los fundidos y el blanco de la muerte solo afectan a la zona de juego).

Comprobación: el marcador decodificado de lo exportado es igual, píxel a píxel, al de la imagen del emulador.

Uso:  py -3.11 tools/export_md_marcador.py
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas
from cpc import HW, LUT
from export_md_room import color_md, rgb_de_md, TINTA_A_MD, tile_md
from profa_pantallas import tile_pens

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
SRC = os.path.join(RAIZ, 'md', 'src')
PREVIA = os.path.join(RAIZ, 'ref', 'out', 'md_previa')
CORRECTOR_NUMEROS, JUEGO_TILES_2, CORRECTOR_TEXTO = 86, 6, -14
LETRAS = 'MODCP EVANT'      # «MODO CPC/MD» y, en el modo desarrollo, «DEV» y «PANT nn»
VIDAS_FILA, VIDAS_COL = 1, 5


def pens_zona(mem, crtc):
    """Como ref_emu.pinta_zona, pero devuelve las tintas (no el color): líneas x píxeles de modo 0."""
    r1, r6, r9 = crtc[1] or 32, crtc[6] or 16, (crtc[9] & 31) + 1
    ma = crtc[12] << 8 | crtc[13]
    img = np.zeros((r6 * r9, r1 * 2 * 2), np.uint8)
    for fila in range(r6):
        for ra in range(r9):
            base = ((ma & 0x3000) << 2) | ((ra & 7) << 11)
            fila_ma = ma + fila * r1
            datos = np.array([mem[base | ((((fila_ma + x) & 0x3FF) << 1) + k)] for x in range(r1) for k in (0, 1)], np.uint8)
            img[fila * r9 + ra] = LUT[datos].reshape(-1)
    return img


def main():
    cpc = CPC(SNA, parse_teclas('3600-3610:espacio,4000-4010:3'))
    for _ in range(4200): cpc.run_frame()
    mem = cpc.m.memory
    crtc, ink, _modo = cpc.zona['marcador']
    sym = cpc.sym
    a = sym['TINTAS_JUEGO']
    assert [0x40 | (v & 31) for v in mem[a + 1:a + 17]] == [i & 31 | 0x40 for i in ink[:16]], 'tintas del marcador != TINTAS_JUEGO'
    pens = pens_zona(mem, crtc)                          # 64 x 128
    assert pens.shape == (64, 128), pens.shape
    nvidas = mem[sym['SPRITE0'] + 19]
    print('marcador %dx%d píxeles de modo 0; vidas en el emulador: %d' % (pens.shape[1], pens.shape[0], nvidas))

    # tiles: dígitos primero
    tiles, indice = [], {}
    for d in range(10):
        t = tile_pens(mem, JUEGO_TILES_2, d + CORRECTOR_NUMEROS)
        tiles.append(tile_md(t))
    mapa = []
    for fila in range(8):
        for col in range(32):
            t = pens[fila * 8:fila * 8 + 8, col * 4:col * 4 + 4]
            if fila == VIDAS_FILA and col == VIDAS_COL:
                assert (t == tile_pens(mem, JUEGO_TILES_2, nvidas + CORRECTOR_NUMEROS)).all(), 'la casilla de las vidas no es el dígito esperado'
                mapa.append(nvidas)
                continue
            k = t.tobytes()
            if k not in indice:
                indice[k] = len(tiles)
                tiles.append(tile_md(t))
            mapa.append(indice[k])
    letras = []
    for ch in LETRAS:
        t = tile_pens(mem, JUEGO_TILES_2, 147 if ch == ' ' else ord(ch) + CORRECTOR_TEXTO)
        k = t.tobytes()
        if k not in indice:
            indice[k] = len(tiles)
            tiles.append(tile_md(t))
        letras.append(indice[k])
    paleta = [color_md(HW[0x40 | (ink[TINTA_A_MD[i]] & 31)]) for i in range(16)]

    # comprobación: decodificar y comparar
    dec = np.zeros((64, 256), np.uint8)
    for fila in range(8):
        for col in range(32):
            t = tiles[mapa[fila * 32 + col]]
            dec[fila * 8:fila * 8 + 8, col * 8:col * 8 + 8] = np.array(
                [[(w >> (28 - 4 * i)) & 15 for i in range(8)] for w in t], np.uint8)
    esperado = np.array(TINTA_A_MD, np.uint8)[np.repeat(pens, 2, axis=1)]
    print('exportado = emulador (pixel a pixel):', bool((dec == esperado).all()))
    assert (dec == esperado).all()
    pal_rgb = np.array([rgb_de_md(c) for c in paleta], np.uint8)
    os.makedirs(PREVIA, exist_ok=True)
    tira = np.zeros((8, 8 * len(LETRAS)), np.uint8)       # vista previa de las letras
    for n, i in enumerate(letras):
        tira[:, n * 8:n * 8 + 8] = np.array([[(w >> (28 - 4 * j)) & 15 for j in range(8)] for w in tiles[i]], np.uint8)
    Image.fromarray(pal_rgb[tira]).resize((tira.shape[1] * 8, 64), Image.NEAREST).save(os.path.join(PREVIA, 'letras.png'))
    Image.fromarray(pal_rgb[dec]).resize((512, 128), Image.NEAREST).save(os.path.join(PREVIA, 'marcador.png'))

    with open(os.path.join(SRC, 'marcador_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_marcador.py: no editar (datos del original, fuera de git)\n')
        f.write('#pragma once\n#include <genesis.h>\n\n')
        f.write('#define MARCADOR_W 32\n#define MARCADOR_H 8\n#define MARCADOR_TILE_COUNT %d\n' % len(tiles))
        f.write('#define MARCADOR_VIDAS_FILA %d\n#define MARCADOR_VIDAS_COL %d    // casilla de las vidas; su tile es el dígito (0-9)\n\n'
                % (VIDAS_FILA, VIDAS_COL))
        f.write('extern const u16 marcador_palette[16];                  // PAL2\n')
        f.write('extern const u32 marcador_tiles[MARCADOR_TILE_COUNT * 8];   // los 10 primeros son los dígitos 0-9\n')
        f.write('extern const u16 marcador_map[MARCADOR_W * MARCADOR_H];     // índice de tile; muestra las 9 vidas\n')
        f.write('// índices en marcador_letras de las letras de la tipografía del juego (el tile es marcador_letras[LETRA_x])\n')
        for n, ch in enumerate(LETRAS):
            f.write('#define LETRA_%s %d\n' % ('ESPACIO' if ch == ' ' else ch, n))
        f.write('extern const u16 marcador_letras[%d];\n' % len(LETRAS))
    with open(os.path.join(SRC, 'marcador_data.c'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_marcador.py: no editar (datos del original, fuera de git)\n')
        f.write('#include "marcador_data.h"\n\n')
        f.write('const u16 marcador_palette[16] = {%s};\n\n' % ','.join('0x%03X' % c for c in paleta))
        f.write('const u32 marcador_tiles[MARCADOR_TILE_COUNT * 8] = {\n')
        for t in tiles: f.write('    %s,\n' % ','.join('0x%08X' % w for w in t))
        f.write('};\n\n')
        f.write('const u16 marcador_map[MARCADOR_W * MARCADOR_H] = {\n')
        for fila in range(8): f.write('    %s,\n' % ','.join(str(v) for v in mapa[fila * 32:fila * 32 + 32]))
        f.write('};\n\n')
        f.write('const u16 marcador_letras[%d] = {%s};\n' % (len(LETRAS), ','.join(str(v) for v in letras)))
    print('%d tiles; paleta %s' % (len(tiles), ' '.join('%03X' % c for c in paleta)))
    print('escrito md/src/marcador_data.c/.h; vista previa ref/out/md_previa/marcador.png')


if __name__ == '__main__':
    main()
