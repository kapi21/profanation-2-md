"""Fondo del título (sala 0 del original, PANTALLA_MENU, con el logo PROFANATION 2) -> md/src/menu_data.c/.h (fuera de git).

En el original el título es la sala 0 (casi vacía: unos ladrillos y dos gotas) y encima `Vuelca_Marcador` copia las 64
líneas del marcador (#4000: el logo) en las líneas 13-76 de la zona de juego, borra unas filas con TILE_FONDO y pinta dos
supertiles. En vez de portar esa rutina se toma el resultado del emulador del original (ref_emu.py):
- líneas 0-79: la zona de juego tal como queda en el menú. Las gotas (sprites por software) están pintadas encima, así que
  se hacen 5 capturas en momentos distintos y en cada píxel se queda el valor que más se repite (las gotas se mueven).
- fila 1 (líneas 8-15): vacía (allí escribe Scroll_Texto los créditos, con espacios: md/src/menus.c los pone en el plano A).
- líneas 80-127: la sala 0 del port de Pinta_Pantalla (profa_pantallas.py); comprobado que coincide con las capturas fuera
  de las gotas y de los textos del menú.
Mismos tiles de MD y paleta que tools/export_md_room.py (tintas 0/15 cambiadas, TINTAS_JUEGO). Los enemigos de la sala 0 (dos
gotas) van en malos_data (tools/export_md_malos.py, pantalla 0).

Uso:  py -3.11 tools/export_md_menu.py
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ
from cpc import HW
from export_md_room import tile_md, color_md, rgb_de_md, TINTA_A_MD
from export_md_marcador import pens_zona
from profa_pantallas import pinta_pantalla, TINTA_FONDO
from logo_md import pon_md

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_es.sna')
SRC = os.path.join(RAIZ, 'md', 'src')
PREVIA = os.path.join(RAIZ, 'ref', 'out', 'md_previa')
PANTALLA_MENU = 0
LINEA_SALA = 80                 # desde aquí, la sala 0 del port
CAPTURAS = (1, 13, 29, 47, 71)  # cuadros tras el primer Imprime_Texto del menú (el contador sube al acabar el cuadro)


def capturas():
    cpc = CPC(SNA)
    inicio = []
    cpc.parada('IMPRIME_TEXTO', lambda c: inicio.append(c.frame) if not inicio and c.m.hl == c.sym['TEXTO_MENU1'] else None)
    caps = []
    while len(caps) < len(CAPTURAS):
        cpc.run_frame()
        if cpc.frame > 120 * 50: raise RuntimeError('el original no llega al menú')
        if inicio and cpc.frame - inicio[0] in CAPTURAS:
            caps.append(pens_zona(cpc.m.memory, cpc.zona['juego'][0]).copy())
    mem = bytes(cpc.m.memory[0:0x10000])
    return np.array(caps), mem, cpc.sym


def main():
    caps, mem, sym = capturas()
    moda = np.zeros(caps.shape[1:], np.uint8)
    for y in range(caps.shape[1]):
        for x in range(caps.shape[2]):
            moda[y, x] = np.bincount(caps[:, y, x]).argmax()
    p = pinta_pantalla(mem, sym, PANTALLA_MENU)
    pens = p.pens.copy()
    pens[:LINEA_SALA] = moda[:LINEA_SALA]
    pens[8:16] = TINTA_FONDO
    # comprobación: debajo de LINEA_SALA la sala del port = las capturas, salvo gotas y textos del menú (filas 11, 13 y 15)
    distintos = (moda[LINEA_SALA:] != p.pens[LINEA_SALA:])
    for f in (11, 13, 15): distintos[(f * 8 - LINEA_SALA):(f * 8 + 8 - LINEA_SALA)] = False
    print('sala 0 del port vs capturas (líneas %d-127, sin las filas del menú): %d píxeles distintos' % (LINEA_SALA, distintos.sum()))
    assert distintos.sum() < 40, 'la sala 0 no coincide con el original'

    a = sym['TINTAS_JUEGO']
    tintas = [0x40 | (v & 31) for v in mem[a + 1:a + 17]]
    paleta = [color_md(HW[tintas[TINTA_A_MD[i]]]) for i in range(16)]
    # extra del port: «MD» centrado sobre el logo (sus letras pequeñas empiezan aquí en la línea 51)
    pens = pon_md(pens, tintas, 32, 51, 13)
    vacio = tile_md(np.full((8, 4), TINTA_FONDO, np.uint8))
    tiles, indice, mapa = [vacio], {tuple(vacio): 0}, []
    for fila in range(16):
        for col in range(32):
            t = tile_md(pens[fila * 8:fila * 8 + 8, col * 4:col * 4 + 4])
            k = tuple(t)
            if k not in indice: indice[k] = len(tiles); tiles.append(t)
            mapa.append(indice[k])
    dec = np.zeros((128, 256), np.uint8)
    for fila in range(16):
        for col in range(32):
            t = tiles[mapa[fila * 32 + col]]
            dec[fila * 8:fila * 8 + 8, col * 8:col * 8 + 8] = np.array([[(w >> (28 - 4 * i)) & 15 for i in range(8)] for w in t], np.uint8)
    assert (dec == np.array(TINTA_A_MD, np.uint8)[np.repeat(pens, 2, axis=1)]).all()
    print('título: %d tiles' % len(tiles))
    os.makedirs(PREVIA, exist_ok=True)
    rgb = np.array([rgb_de_md(c) for c in paleta], np.uint8)
    Image.fromarray(rgb[dec]).resize((512, 256), Image.NEAREST).save(os.path.join(PREVIA, 'menu.png'))
    with open(os.path.join(SRC, 'menu_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_menu.py: no editar (datos del original, fuera de git)\n#pragma once\n'
                '#include <genesis.h>\n\n#define MENU_TILE_COUNT %d\n' % len(tiles))
        f.write('extern const u32 menu_tiles[MENU_TILE_COUNT * 8];\n')
        f.write('extern const u16 menu_map[32 * 16];        // título (zona de juego, 32x16): índice de tile\n')
        f.write('extern const u16 menu_palette[16];         // TINTAS_JUEGO (PAL0)\n')
    with open(os.path.join(SRC, 'menu_data.c'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_menu.py: no editar (datos del original, fuera de git)\n#include "menu_data.h"\n\n')
        f.write('const u32 menu_tiles[MENU_TILE_COUNT * 8] = {\n')
        for t in tiles: f.write('    %s,\n' % ','.join('0x%08X' % w for w in t))
        f.write('};\nconst u16 menu_map[32 * 16] = {\n')
        for fila in range(16): f.write('    %s,\n' % ','.join(str(v) for v in mapa[fila * 32:fila * 32 + 32]))
        f.write('};\nconst u16 menu_palette[16] = {%s};\n' % ','.join('0x%03X' % c for c in paleta))
    print('escrito md/src/menu_data.c/.h; vista previa ref/out/md_previa/menu.png')


if __name__ == '__main__':
    main()
