"""Exporta pantallas de Profanation 2 a datos de Mega Drive (md/src/room_data.c/.h, fuera de git).

- Tiles: cada tile del CPC (4x8 pixeles de modo 0) doblado de ancho es un tile de MD de 8x8 exacto. Tinta i -> índice i
  de PAL0, salvo las tintas 0 y 15, que se intercambian: en la MD el índice 0 es transparente y deja ver el color de
  fondo del VDP, y en el original la tinta 15 es el negro del fondo y del borde (#54) y la 0 es verde (#56). Así el
  fondo del VDP (PAL0[0]) es negro y el verde no se pierde. El tile de fondo (BYTE_FONDO_PANTALLA = #FF, tinta 15) es
  el índice 0 de la MD: el tile 0 vacío del VDP sirve de fondo.
- Mapa: 32x16 celdas por pantalla, u16 = índice de tile (desde 0) | bit 11 si va en espejo (hflip del VDP).
  En la ROM se suma TILE_USER_INDEX y la paleta.
- Durezas: 32x16 bytes con la dureza lógica (0 vacío, 1 total, 2 matan, 3 objeto), leída como Lee_Durezas, y
  MAPA_DUREZAS tal cual (128 bytes, el formato que lee md/src/prota.c).
- Paleta: TINTAS_JUEGO (la única del juego; TINTAS_JUEGO1-4 son los pasos del fundido) al nivel de MD más cercano.

Los datos salen del port de Pinta_Pantalla (tools/profa_pantallas.py), comprobado contra el original con
tools/check_pantallas.py (55 de 55 pantallas idénticas). Aquí se vuelve a comprobar que lo exportado, decodificado,
da los mismos pixeles que el port, y se guarda una vista previa con los colores de MD.

- Puzles al azar (pantallas 4, 8, 9 y 11): el original elige al empezar la partida una de 4 combinaciones
  (Inicializa_tramas_aleatorias, Pas_Interrupcion & 3). Cada una de esas pantallas se exporta 4 veces (una por variante)
  y room_variante dice cuál es cada copia (255 = pantalla sin puzle al azar).

Uso:  py -3.11 tools/export_md_room.py [pantallas...]      (por defecto: PANTALLAS_JUEGO)
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ
from cpc import HW
from profa_pantallas import PANT_AZAR2, pinta_pantalla, tile_pens, dureza, TINTA_FONDO, PANTALLAS_AZAR, puntero_azar, w16, DATOS_AZAR

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
SRC = os.path.join(RAIZ, 'md', 'src')
PREVIA = os.path.join(RAIZ, 'ref', 'out', 'md_previa')
MD_NIVELES = np.array([0, 36, 73, 109, 146, 182, 219, 255])
# Pantallas exportadas: 1-55. La 27-29 son las de la intro (sin navegación, fuera de las zonas).
# La 55 es la del final (PANTALLA_55 / pantallafinal.txt; nav ARR=53; sin enemigos ni objetos).
# Zonas (grupos conectados por los bordes): 1-13, 14-26, 30-41 y 42-54; se pasa de una a otra al resolver un puzle.
# Las pantallas 34 y 38 tienen un supertile a medio tile (x = 140 y x = 172): las celdas que toca se exportan como
# tiles combinados, sacados de los pixeles ya pintados (p.compuestas); las durezas del original van igual en la
# rejilla de 8, así que la lógica no cambia.
PANTALLAS_JUEGO = list(range(1, 56))


def color_md(rgb):
    """RGB del CPC -> palabra de color de la MD (0000 BBB0 GGG0 RRR0), nivel más cercano (como mdgfx.snap_md de OPA)."""
    r, g, b = (int(np.abs(MD_NIVELES - v).argmin()) for v in rgb)
    return (b << 9) | (g << 5) | (r << 1)


def rgb_de_md(c):
    return tuple(int(MD_NIVELES[(c >> s) & 7]) for s in (1, 5, 9))


TINTA_A_MD = list(range(16)); TINTA_A_MD[0], TINTA_A_MD[15] = 15, 0     # intercambio de 0 y 15 (ver arriba)


def tile_md(pens8x4):
    """8x4 tintas -> 8 palabras de 32 bits (8 pixeles de 4 bits por fila, cada tinta doble de ancho)."""
    filas = []
    for fila in pens8x4:
        v = 0
        for p in np.repeat(fila, 2):
            v = (v << 4) | TINTA_A_MD[int(p)]
        filas.append(v)
    return filas


def celda_md(mem, p, fila, col, tiles, indice):
    """Valor del mapa de MD de la celda: tile del original (con espejo) o, si la toca un tile fuera de la rejilla,
    un tile combinado con los pixeles finales (clave ('px', bytes))."""
    if (fila, col) in p.compuestas:
        pens = p.pens[fila * 8:fila * 8 + 8, col * 4:col * 4 + 4]
        if (pens == TINTA_FONDO).all(): return 0
        clave = ('px', pens.tobytes())
        if clave not in indice:
            indice[clave] = len(tiles)
            tiles.append(tile_md(pens))
        return indice[clave]
    c = p.celdas[fila][col]
    if c is None: return 0
    juego, tile, espejo = c
    if (juego, tile) not in indice:
        indice[(juego, tile)] = len(tiles)
        tiles.append(tile_md(tile_pens(mem, juego, tile)))
    return indice[(juego, tile)] | (0x800 if espejo else 0)


def memoria():
    cpc = CPC(SNA)
    for _ in range(50): cpc.run_frame()          # el arranque genera MAPA_PANTALLAS y MAPA_STILES
    return bytes(cpc.m.memory[0:0x10000]), cpc.sym


def main():
    pantallas = [int(x) for x in sys.argv[1:]] or PANTALLAS_JUEGO
    mem, sym = memoria()
    # comprobación de las variantes: lo que el arranque del original dejó en dstile_pantallaN es una de las 4
    actual = [w16(mem, sym['DSTILE_PANTALLA%d' % n]) for n in PANTALLAS_AZAR]
    elegidas = [v for v in range(4) if [puntero_azar(mem, sym, n, v) for n in PANTALLAS_AZAR] == actual]
    print('variante del puzle en la memoria del original: %s' % (elegidas or 'NINGUNA (revisar DATOS_AZAR)'))
    entradas = [(n, v) for n in pantallas for v in (range(4) if n in PANTALLAS_AZAR else [255])]
    a = sym['TINTAS_JUEGO']
    tintas = [0x40 | (v & 31) for v in mem[a + 1:a + 17]]          # el primer byte es el borde
    paleta = [color_md(HW[tintas[TINTA_A_MD[i]]]) for i in range(16)]   # índice de MD -> tinta del original

    tiles = []                                     # lista de 8 palabras por tile
    indice = {}                                    # (juego, tile) -> índice
    fondo = tile_md(np.full((8, 4), TINTA_FONDO, np.uint8))
    tiles.append(fondo)
    mapas, durezas, navs, crudas = [], [], [], []
    for n, var in entradas:
        p = pinta_pantalla(mem, sym, n, variante=None if var == 255 else var)
        if p.fuera_rejilla:
            print('pantalla %d: %d tiles fuera de la rejilla de 8 -> %d celdas combinadas'
                  % (n, len(p.fuera_rejilla), len(p.compuestas)))
        mapa = [celda_md(mem, p, fila, col, tiles, indice) for fila in range(16) for col in range(32)]
        mapas.append(mapa)
        durezas.append([dureza(p.durezas, col, fila) for fila in range(16) for col in range(32)])
        navs.append([v if v == 255 or v in pantallas else 255 for v in p.nav])   # sin salida a pantallas no exportadas
        crudas.append(list(p.durezas))
        # comprobación: decodificar lo exportado y comparar con el port
        dec = np.zeros((128, 256), np.uint8)
        for fila in range(16):
            for col in range(32):
                v = mapa[fila * 32 + col]
                t = tiles[v & 0x7FF]
                bloque = np.array([[(w >> (28 - 4 * i)) & 15 for i in range(8)] for w in t], np.uint8)
                if v & 0x800: bloque = bloque[:, ::-1]
                dec[fila * 8:fila * 8 + 8, col * 8:col * 8 + 8] = bloque
        esperado = np.array(TINTA_A_MD, np.uint8)[np.repeat(p.pens, 2, axis=1)]
        iguales = (dec == esperado).all()
        nombre = '%d' % n if var == 255 else '%d (variante %d)' % (n, var)
        print('pantalla %s: %s; nav %s' % (nombre, 'exportada = port (pixel a pixel)' if iguales else 'DISTINTA del port', p.nav))
        os.makedirs(PREVIA, exist_ok=True)
        pal_rgb = np.array([rgb_de_md(c) for c in paleta], np.uint8)
        Image.fromarray(pal_rgb[dec]).resize((512, 256), Image.NEAREST).save(os.path.join(PREVIA, 'pantalla%02d.png' % n if var == 255 else 'pantalla%02d_v%d.png' % (n, var)))

    exporta_statics(mem, sym, tiles, indice)

    # C
    with open(os.path.join(SRC, 'room_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_room.py: no editar (datos del original, fuera de git)\n')
        f.write('#ifndef ROOM_DATA_H\n#define ROOM_DATA_H\n\n#include "objetos.h"                // tipos u8/u16 (con SGDK o en PC)\n\n')
        f.write('#define ROOM_W 32\n#define ROOM_H 16\n#define ROOM_COUNT %d\n#define ROOM_TILE_COUNT %d\n#define ROOM_SIN_VARIANTE 255\n\n' % (len(entradas), len(tiles)))
        f.write('extern const u16 room_palette[16];\n')
        f.write('extern const u32 room_tiles[ROOM_TILE_COUNT * 8];\n')
        f.write('extern const u8 room_numbers[ROOM_COUNT];          // número de pantalla del original\n')
        f.write('extern const u8 room_variante[ROOM_COUNT];        // puzle al azar: Pas_Interrupcion & 3 (255 = no tiene)\n')
        f.write('extern const u8 room_nav[ROOM_COUNT][4];          // izq, der, arr, aba (255 = nada)\n')
        f.write('extern const u16 room_maps[ROOM_COUNT][ROOM_W * ROOM_H];   // tile | 0x800 = espejo\n')
        f.write('extern const u8 room_hard[ROOM_COUNT][ROOM_W * ROOM_H];    // 0 vacío, 1 total, 2 matan, 3 objeto\n')
        f.write('extern const u8 room_durezas[ROOM_COUNT][128];     // MAPA_DUREZAS del original (para prota.c)\n')
        f.write('\n#endif\n')
    with open(os.path.join(SRC, 'room_data.c'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_room.py: no editar (datos del original, fuera de git)\n')
        f.write('#include "room_data.h"\n\n')
        f.write('const u16 room_palette[16] = {%s};\n\n' % ','.join('0x%03X' % c for c in paleta))
        f.write('const u32 room_tiles[ROOM_TILE_COUNT * 8] = {\n')
        for t in tiles: f.write('    %s,\n' % ','.join('0x%08X' % w for w in t))
        f.write('};\n\n')
        f.write('const u8 room_numbers[ROOM_COUNT] = {%s};\n\n' % ','.join(str(n) for n, _ in entradas))
        f.write('const u8 room_variante[ROOM_COUNT] = {%s};\n\n' % ','.join(str(v) for _, v in entradas))
        f.write('const u8 room_nav[ROOM_COUNT][4] = {%s};\n\n' % ','.join('{%s}' % ','.join(str(v) for v in nv) for nv in navs))
        f.write('const u16 room_maps[ROOM_COUNT][ROOM_W * ROOM_H] = {\n')
        for m in mapas:
            f.write('  {\n')
            for fila in range(16): f.write('    %s,\n' % ','.join('0x%03X' % v for v in m[fila * 32:fila * 32 + 32]))
            f.write('  },\n')
        f.write('};\n\n')
        f.write('const u8 room_hard[ROOM_COUNT][ROOM_W * ROOM_H] = {\n')
        for d in durezas:
            f.write('  {\n')
            for fila in range(16): f.write('    %s,\n' % ','.join(str(v) for v in d[fila * 32:fila * 32 + 32]))
            f.write('  },\n')
        f.write('};\n\n')
        f.write('const u8 room_durezas[ROOM_COUNT][128] = {\n')
        for d in crudas: f.write('  {%s},\n' % ','.join(str(v) for v in d))
        f.write('};\n')
    print('%d tiles; paleta %s' % (len(tiles), ' '.join('%03X' % c for c in paleta)))
    print('escrito md/src/room_data.c/.h')


# ---- Objetos (statics) -> md/src/statics_data.c/.h
SALAS_OBJETOS = range(1, 56)                     # 1-54 juego + 55 final (sin objetos)
CONS = {'OBJETO_NORMAL_CONS': 'CONS_NORMAL', 'OBJETO_TRAMA_CONS': 'CONS_TRAMA', 'OBJETO_TT_CONS': 'CONS_TRAMA',
        'OBJETO_TRAMAPUZZLE_CONS': 'CONS_TRAMAPUZZLE', 'OBJETO_PUZZLE_CONS': 'CONS_PUZZLE',
        'OBJETO_PUERTA_CONS': 'CONS_PUERTA',
        'OBJETO_T2_CONS': 'CONS_T2', 'OBJETO_T3_CONS': 'CONS_T3', 'FINAL_CONS': 'CONS_FINAL', 'OBJETO_ALEATORIO_CONS': 'CONS_NORMAL_AZAR', 'OBJETO_ALEATORIO_T_CONS': 'CONS_TRAMA_AZAR'}
TRIG = {'OBJETO_NULO_TRIGGER': 'TRIG_NULO', 'OBJETO_PUZZLE_TRIGGER': 'TRIG_NULO', 'OBJETO_PUERTA_TRIGGER': 'TRIG_NULO',
        'OBJETO_NORMAL_TRIGGER': 'TRIG_NORMAL', 'OBJETO_TRAMA_TRIGGER': 'TRIG_TRAMA', 'OBJETO_TT_TRIGGER': 'TRIG_TRAMA',
        'OBJETO_TRAMAPUZZLE_TRIGGER': 'TRIG_TRAMAPUZZLE',
        'FINAL_TRIGGER': 'TRIG_FINAL', 'OBJETO_PUZZLE3_TRIGGER': 'TRIG_PUZZLE3', 'OBJETO_CIERRAPUZZLE3_TRIGGER': 'TRIG_CIERRA3',
        'OBJETO_PUZZLE2_TRIGGER': 'TRIG_PUZZLE2', 'OBJETO_CIERRAPUZZLE2_TRIGGER': 'TRIG_CIERRA2',
        'OBJETO_ALEATORIO_TRIGGER': 'TRIG_NORMAL', 'OBJETO_ALEATORIO_T_TRIGGER': 'TRIG_TRAMA'}

def exporta_statics(mem, sym, tiles, indice):
    from profa_pantallas import nombre_rutina, NUMERO_OBJETOS

    stiles, stile_k = [], {}                     # supertiles de objetos: (cabecera, [(tile_md, tile_original)])

    def stile(hl):
        if hl not in stile_k:
            cab = mem[hl]
            juego = 6 if cab & 0x80 else 5
            lista = []
            for i in range(((cab >> 4) & 7) * (cab & 15)):
                t = mem[hl + 1 + i]
                if (juego, t) not in indice:
                    indice[(juego, t)] = len(tiles)
                    tiles.append(tile_md(tile_pens(mem, juego, t)))
                lista.append((indice[(juego, t)], t))
            stile_k[hl] = len(stiles)
            stiles.append((cab & 0x7F, lista))
        return stile_k[hl]

    def una(nombres, tabla, que):
        r = {tabla[k] for k in nombres if k in tabla}
        if len(r) != 1: raise NotImplementedError('%s %s' % (que, nombres))
        return r.pop()

    defs, ini, num, azar = [], [0] * 56, [0] * 56, {}
    for n in SALAS_OBJETOS:
        p = pinta_pantalla(mem, sym, n)
        ini[n] = len(defs)
        for st in p.statics:
            try:
                cons = una(nombre_rutina(sym, st.cons), CONS, 'constructor')
                trig = una(nombre_rutina(sym, st.trigger), TRIG, 'trigger')
            except NotImplementedError as ex:
                print('objeto %d de la pantalla %d omitido (sin portar): %s' % (st.id, n, ex)); continue
            if st.id in PANT_AZAR2:
                a = sym['DSTILE_PANTALLA4']
                azar[st.id] = [stile(w16(mem, sym[DATOS_AZAR[v]] + sym['DSTILE_PANTALLA%d' % PANT_AZAR2[st.id]] - a))
                               for v in range(4)]
                k = azar[st.id][0]
            else:
                k = stile(w16(mem, st.stile) if cons == 'CONS_PUZZLE' else st.stile)
            defs.append((st.id, st.tipo, st.x, st.y, k, int(st.espejo), cons, trig, st.tag))
        num[n] = len(defs) - ini[n]
    fp = stile(sym['DSTILE_FP'])
    colores = [stile(sym['DSTILE_T%d' % c]) for c in (85, 86, 87, 88)]      # indicador del puzle 13 (dstile_puzzle13)
    puerta26 = stile(sym['DSTILE_126'])                                   # puerta que abre el puzle 2
    t2 = [stile(w16(mem, sym['TABLA_PUZZLE2'] + 2 * i)) for i in range(4)]     # tabla_puzzle2
    puzzle11 = [list(mem[sym[DATOS_AZAR[v]] + 20:sym[DATOS_AZAR[v]] + 24]) for v in range(4)]   # objeto_puzzle11-14
    t3 = [stile(w16(mem, sym['TABLA_PUZZLE3'] + 2 * i)) for i in range(4)]     # tabla_puzzle3
    puzzle21 = [list(mem[sym[DATOS_AZAR[v]] + 32:sym[DATOS_AZAR[v]] + 36]) for v in range(4)]   # objeto_puzzle21-24
    puerta13 = stile(sym['DSTILE_02'])                                    # puerta que abre el puzle 13
    a, mov = sym['TABLA_MOV_OBJETOS'], []
    while mem[a] != 255: mov.append(list(mem[a:a + 5])); a += 5
    orden = [list(mem[sym[DATOS_AZAR[v]] + 16:sym[DATOS_AZAR[v]] + 20]) for v in range(4)]   # objeto_puzzle1
    off, o = [], 0
    for _, lista in stiles: off.append(o); o += len(lista)

    with open(os.path.join(SRC, 'statics_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_room.py: no editar (datos del original, fuera de git)\n')
        f.write('#ifndef STATICS_DATA_H\n#define STATICS_DATA_H\n\n#include "objetos.h"\n\n')
        f.write('#define NUM_STILES_OBJ %d\n#define STILE_FP %d\n#define STILE_PUERTA13 %d\n#define NUM_MOV %d\n#define STILE_PUERTA26 %d\n\n'
                % (len(stiles), fp, puerta13, len(mov), puerta26))
        f.write('extern const StaticDef statics_def[];\n')
        f.write('extern const u8 statics_ini[56], statics_num[56];       // por número de pantalla del original\n')
        f.write('extern const u8 stile_cab[NUM_STILES_OBJ];             // bits 6-4 ancho, 3-0 alto\n')
        f.write('extern const u16 stile_off[NUM_STILES_OBJ];            // en stile_md / stile_orig\n')
        f.write('extern const u16 stile_md[];                           // tile de room_tiles (0 = fondo)\n')
        f.write('extern const u8 stile_orig[];                          // número de tile del original (durezas)\n')
        f.write('extern const u8 stile_colores13[4];                    // dstile_t85..t88 (indicador del puzle 13)\n')
        f.write('extern const u8 tabla_mov_objetos[NUM_MOV][5];         // trama, llave, puerta, salaA, salaB\n')
        f.write('extern const u8 objeto_puzzle1[4][4];                  // por variante (Pas_Interrupcion & 3)\n')
        f.write('extern const u8 stile_azar[NUMERO_OBJETOS][4];         // supertile al azar (zona 2), por variante\n')
        f.write('extern const u8 stile_puzzle2[4];                      // tabla_puzzle2\n')
        f.write('extern const u8 stile_puzzle3[4];                      // tabla_puzzle3\n')
        f.write('extern const u8 objeto_puzzle21[4][4];                 // solución del puzle 3 por variante\n')
        f.write('extern const u8 objeto_puzzle11[4][4];                 // solución del puzle 2 por variante\n')
        f.write('\n#endif\n')
    with open(os.path.join(SRC, 'statics_data.c'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_room.py: no editar (datos del original, fuera de git)\n')
        f.write('#include "statics_data.h"\n\n')
        f.write('const StaticDef statics_def[] = {\n')
        for d in defs: f.write('    {%d, %d, %d, %d, %d, %d, %s, %s, %d},\n' % d)
        f.write('    {255, 0, 0, 0, 0, 0, 0, 0, 0}\n};\n\n')
        f.write('const u8 statics_ini[56] = {%s};\n' % ','.join(map(str, ini)))
        f.write('const u8 statics_num[56] = {%s};\n\n' % ','.join(map(str, num)))
        f.write('const u8 stile_cab[NUM_STILES_OBJ] = {%s};\n' % ','.join('0x%02X' % c for c, _ in stiles))
        f.write('const u16 stile_off[NUM_STILES_OBJ] = {%s};\n' % ','.join(map(str, off)))
        f.write('const u16 stile_md[] = {%s};\n' % ','.join(str(m) for _, l in stiles for m, _ in l))
        f.write('const u8 stile_orig[] = {%s};\n' % ','.join(str(t) for _, l in stiles for _, t in l))
        f.write('const u8 stile_colores13[4] = {%s};\n\n' % ','.join(map(str, colores)))
        f.write('const u8 tabla_mov_objetos[NUM_MOV][5] = {%s};\n' % ','.join('{%s}' % ','.join(map(str, m)) for m in mov))
        f.write('const u8 stile_azar[NUMERO_OBJETOS][4] = {%s};\n' % ','.join('{%s}' % ','.join(map(str, azar.get(i, [0] * 4))) for i in range(66)))
        f.write('const u8 stile_puzzle3[4] = {%s};\n' % ','.join(map(str, t3)))
        f.write('const u8 objeto_puzzle21[4][4] = {%s};\n' % ','.join('{%s}' % ','.join(map(str, o)) for o in puzzle21))
        f.write('const u8 stile_puzzle2[4] = {%s};\n' % ','.join(map(str, t2)))
        f.write('const u8 objeto_puzzle11[4][4] = {%s};\n' % ','.join('{%s}' % ','.join(map(str, o)) for o in puzzle11))
        f.write('const u8 objeto_puzzle1[4][4] = {%s};\n' % ','.join('{%s}' % ','.join(map(str, o)) for o in orden))
    # Para md/tests/test_objetos.c: durezas y mapa de cada pantalla con los objetos (port de Python, comprobado contra
    # el original con check_pantallas.py --objetos). Las pantallas con puzle al azar, con la variante 1.
    with open(os.path.join(RAIZ, 'ref', 'out', 'objetos_esperado.txt'), 'w') as f:
        for n in SALAS_OBJETOS:
            q = pinta_pantalla(mem, sym, n, variante=1, objetos=True)
            antes = len(tiles)
            mapa = [celda_md(mem, q, fila, col, tiles, indice) for fila in range(16) for col in range(32)]
            assert len(tiles) == antes, 'sala %d: tile nuevo al poner los objetos' % n
            f.write('sala %d\n%s\n%s\n' % (n,' '.join(map(str, q.durezas)), ' '.join(map(str, mapa))))
    print('objetos: %d en %d salas, %d supertiles; %d tiles en total' % (len(defs), sum(1 for x in num if x), len(stiles), len(tiles)))


if __name__ == '__main__':
    main()
