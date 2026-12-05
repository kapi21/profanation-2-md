"""Datos del prota para la MD y trazas para la prueba en PC.

1. md/src/prota_data.c/.h (fuera de git): las tablas de salto PATH_SALTO_* leídas de la memoria del original ya
   ensamblado (pares de bytes hasta el 255).
2. ref/out/trazas/trazas.txt: las trazas de tools/trace_prota.py (JSON) en texto plano para md/tests/test_prota.c.
   Por secuencia:  N <nombre> <n.º de durezas>  /  D <128 bytes>  (una por versión)  /  P ... (una por paso):
     frame dur teclado0 pas_int nav0 nav1 nav2 nav3 pantalla_sig check_objeto
     antes:   id ancho alto x antx y anty dspr spr spr_a mirada path_id path_ofs checks vidas
     despues: (los mismos 15)
     pantalla_sig check_objeto (después)
   dspr = índice en DSPR (255 = otra); path_id = índice en PATHS (255 = ninguno).

Uso:  py -3.11 tools/export_md_prota.py      (antes: tools/build_ref.py y tools/trace_prota.py)
"""
import os, sys, glob, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import RAIZ
from export_md_room import memoria

SRC = os.path.join(RAIZ, 'md', 'src')
TRAZAS = os.path.join(RAIZ, 'ref', 'out', 'trazas')
# mismo orden que el enum DSPR_* de md/src/prota.h
DSPR = ['REPOSO', 'ANDAR', 'CAYENDO', 'AGACHAR', 'SALTAR', 'SALTAR_CORTO', 'SALTAR_VL', 'SALTAR_CVL']
PATHS = ['PATH_SALTO_VERTICAL', 'PATH_SALTO_VERTICAL_IZQDA', 'PATH_SALTO_VERTICAL_DCHA',
         'PATH_SALTO_VERTICAL_CORTO', 'PATH_SALTO_VERTICAL_IZQDA_CORTO', 'PATH_SALTO_VERTICAL_DCHA_CORTO']


def tabla_path(mem, a):
    out = []
    while mem[a] != 255:
        out += [mem[a], mem[a + 1]]
        a += 2
    return out + [255]


def exporta_paths(mem, sym):
    with open(os.path.join(SRC, 'prota_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_prota.py: no editar (datos del original, fuera de git)\n')
        f.write('#pragma once\n#include "prota.h"\n\n')
        f.write('// Caminos de salto (H Data.asm): por paso, horizontal (bajo = derecha, alto = izquierda) y vertical\n')
        f.write('// (bajo = abajo, alto = arriba); 255 acaba.\n')
        for n in PATHS: f.write('extern const u8 %s[];\n' % n)
        f.write('\n#define PROTA_PATH_NUM %d\nextern const u8 *const prota_paths[PROTA_PATH_NUM];   // orden de tools/export_md_prota.py\n' % len(PATHS))
    with open(os.path.join(SRC, 'prota_data.c'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_prota.py: no editar (datos del original, fuera de git)\n')
        f.write('#include "prota_data.h"\n\n')
        for n in PATHS:
            t = tabla_path(mem, sym[n.upper()])
            f.write('const u8 %s[] = {%s};\n' % (n, ','.join(str(v) for v in t)))
            print('%-32s %2d pasos' % (n, len(t) // 2))
        f.write('\nconst u8 *const prota_paths[PROTA_PATH_NUM] = {%s};\n' % ', '.join(PATHS))


def campos(e):
    d = e['dspr'][0]
    dspr = DSPR.index(d[len('DSPR_PROTA_'):]) if d and d[len('DSPR_PROTA_'):] in DSPR else 255
    p, ofs = e['path']
    pid = PATHS.index(p) if p in PATHS else 255
    if pid == 255: ofs = 0
    return [e['ID'], e['ANCHO'], e['ALTO'], e['X'], e['ANTX'], e['Y'], e['ANTY'], dspr, e['SPR'], e['SPR_A'],
            e['MIRADA'], pid, ofs, e['CHECKS'], e['VIDAS']]


def exporta_trazas():
    lineas, total = [], 0
    for fn in sorted(glob.glob(os.path.join(TRAZAS, '*.json'))):
        t = json.load(open(fn, encoding='utf-8'))
        lineas.append('N %s %d' % (t['secuencia'], len(t['durezas'])))
        for d in t['durezas']: lineas.append('D ' + ' '.join(str(v) for v in d))
        for p in t['pasos']:
            g, g2 = p['g_antes'], p['g_despues']
            v = [p['frame'], p['durezas'], g['teclado0'], g['pas_int']] + g['nav'] + [g['pantalla_sig'], g['check_objeto']]
            v += campos(p['antes']) + campos(p['despues']) + [g2['pantalla_sig'], g2['check_objeto']]
            lineas.append('P ' + ' '.join(str(x) for x in v))
            total += 1
    with open(os.path.join(TRAZAS, 'trazas.txt'), 'w', encoding='ascii') as f:
        f.write('\n'.join(lineas) + '\n')
    print('trazas.txt: %d pasos' % total)


def main():
    mem, sym = memoria()
    exporta_paths(mem, sym)
    exporta_trazas()
    print('escrito md/src/prota_data.c/.h y ref/out/trazas/trazas.txt')


if __name__ == '__main__':
    main()
