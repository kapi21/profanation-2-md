"""Exporta los enemigos de las pantallas y sus gráficos a datos de Mega Drive (md/src/malos_data.c/.h, fuera de git).

Tipos portados (TIPOS): la piedra que se deshace (Update_Piedra), la gota (Update_Gota_*), los pinchos (Update_Pinchos*), la flecha (Update_Flecha*) y la familia de patrulla (Update_Malo_Px y
Update_Malo_Px_Wait); el resto se exporta con upd = UPD_NADA (sin actualizar, dibujar ni chocar) hasta que se porten.

- Enemigos por pantalla (Coge_Supersprites): hasta 6 (SPRITE1-6) en el orden de los datos, con Y, X, IDESP, ICAD y el tipo.
  El orden importa: SPRITE1-3 se actualizan en los fotogramas impares de Pas_Interrupcion y SPRITE4-6 en los pares.
- Gráficos: cada fotograma que usa una animación portada, de ancho x alto bytes de modo 0 con las filas intercaladas como
  los de Abu (la fila 2k va a la línea k y la 2k+1 a la k+(alto/2)). En la MD: sprite de ancho/2 x alto/8 tiles en orden de
  columnas, tinta i -> índice i de PAL1 (la 0 es la transparente, como en el original: TABLA_MASCARASH). Los tipos sin
  CHECK_SIMETRIA tienen otro fotograma al mirar a la izquierda o arriba (+OFFSET_SPRITES, Imprime_Sprite_Pantalla).
- Animaciones (DSPR_*): lista de fotogramas (SPR + 1 entradas; se leen de la memoria aunque la tabla sea más corta, como
  hace el original, p. ej. DSPR_LAPIDA) para la derecha y para la izquierda.

Comprobación: en el emulador, en cada pantalla de la zona 1 con Abu parado (como trace_malos.py), cada vez que
Imprime_Sprite_Pantalla pinta un enemigo portado la VRAM tiene que ser el fotograma decodificado aquí sobre el fondo.

Uso:  py -3.11 tools/export_md_malos.py
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas
from cpc import LUT
from export_md_room import memoria, PANTALLAS_JUEGO, rgb_de_md, color_md
from cpc import HW
from profa_pantallas import pinta_pantalla, w16

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
SRC = os.path.join(RAIZ, 'md', 'src')
PREVIA = os.path.join(RAIZ, 'ref', 'out', 'md_previa')
UPD_PX = ['PAJARO_DERECHA', 'HACHA_DERECHA', 'LAPIDA_DERECHA', 'LAPIDA_ABAJO', 'ANILLO_ABAJO', 'ANILLO_DERECHA',
          'ANILLO_IZQUIERDA', 'BOLA_DERECHA', 'BOLA_ABAJO', 'CUCA_ABA_DERECHA', 'CUCA_ARR_DERECHA', 'RAYO_DERECHA',
          'RAYO_VERTICAL', 'SERPIENTE_DERECHA', 'SERPIENTE_IZQUIERDA', 'MOMIA_DERECHA', 'MOMIA_IZQUIERDA',
          'ESCORPION_DERECHA', 'ESCORPION_IZQUIERDA']
UPD_PXWAIT = ['ARANA', 'PIRANA']
TIPOS = {'TIPO_PIEDRA': 'UPD_PIEDRA', 'TIPO_GOTA': 'UPD_GOTA_INI',
         'TIPO_PINCHOS': 'UPD_PINCHOS_INI', 'TIPO_FLECHA_DERECHA': 'UPD_FLECHA_INI',
         'TIPO_FLECHA_IZQUIERDA': 'UPD_FLECHA_INI'}                          # tipo -> rutina _UPD portada (el resto: UPD_NADA)
TIPOS.update({'TIPO_' + n: 'UPD_PX' for n in UPD_PX})
TIPOS.update({'TIPO_' + n: 'UPD_PXWAIT' for n in UPD_PXWAIT})
CHECK_SIM = 0x80                                               # CHECK_SIMETRIA en CHECKS
ZONA1 = list(range(1, 14))


def frame_pens(mem, a, ancho, alto=16):
    """ancho*alto bytes del original -> alto x (2*ancho) tintas (filas intercaladas, como Imprime_Sprite_Pantalla)."""
    pens = np.zeros((alto, 2 * ancho), np.uint8)
    for r in range(alto):
        linea = r if alto == 8 else r // 2 + (alto // 2) * (r % 2)   # 2x8: filas seguidas (un solo bloque de 8 lineas)
        for b in range(ancho):
            pens[linea, 2 * b:2 * b + 2] = LUT[mem[a + r * ancho + b]]
    return pens


def tiles_sprite(pens):
    """alto x (2*ancho) tintas -> tiles de la MD en orden de columnas (SPRITE_SIZE(ancho/2, alto/8)): cada tinta son
    2 píxeles de la MD, así que una columna de tiles son 4 tintas."""
    alto, an = pens.shape
    out = []
    for tx in range(an // 4):
        for ty in range(alto // 8):
            for fila in pens[ty * 8:ty * 8 + 8, 4 * tx:4 * tx + 4]:
                v = 0
                for p in fila: v = (v << 8) | (int(p) << 4) | int(p)
                out.append(v)
    return out


class Graficos:
    """Fotogramas únicos (dirección, ancho, alto) y animaciones (símbolo DSPR, ancho, alto, entradas, simétrico)."""
    def __init__(self, mem, sym):
        self.mem, self.sym = mem, sym
        self.offset = sym['INICIO_SPRITES_IZQ'] - sym['INICIO_SPRITES_DER']
        self.frames, self.frame_id = [], {}
        self.anims, self.anim_id = [], {}

    def frame(self, a, ancho, alto):
        k = (a, ancho, alto)
        if k not in self.frame_id:
            self.frame_id[k] = len(self.frames); self.frames.append(k)
        return self.frame_id[k]

    def anim(self, nombre, ancho, alto, entradas, simetrico):
        k = (nombre, ancho, alto, entradas, simetrico)
        if k not in self.anim_id:
            base = self.sym[nombre]
            der = [self.frame(w16(self.mem, base + 2 * i), ancho, alto) for i in range(entradas)]
            izq = der if simetrico else [self.frame(w16(self.mem, base + 2 * i) + self.offset, ancho, alto)
                                          for i in range(entradas)]
            self.anim_id[k] = len(self.anims); self.anims.append(k + (der, izq))
        return self.anim_id[k]


def comprueba(sym, graf, claves):
    """En cada pantalla de la zona 1 (Abu parado), cada dibujo de un enemigo portado es el fotograma decodificado."""
    res = [0, 0]
    for sala in ZONA1:
        cpc = CPC(SNA, parse_teclas('3600-3610:espacio,4000-4010:3'))
        mem = cpc.m.memory
        estado = {}

        def fuerza(c):
            if c.frame >= 4000 and 'f' not in estado: estado['f'] = c.frame; c.m.a = sala
        cpc.parada('pinta_pantalla', fuerza)
        while 'f' not in estado and cpc.frame < 4200: cpc.run_frame()
        cpc.quita_parada('pinta_pantalla')
        bases = {sym['SPRITE1'] + 22 * i: i + 1 for i in range(6)}
        pend = {}

        def entra(c):
            if c.m.ix not in bases or 'ret' in pend: return
            b = c.m.ix
            dspr = mem[b + 7] | mem[b + 8] << 8
            ancho, alto = mem[b + 1], mem[b + 2]
            if (dspr, ancho, alto) not in claves: return
            sp = c.m.sp
            pend.update(ret=mem[sp] | mem[sp + 1] << 8, sp=sp + 2, x=mem[b + 3], y=mem[b + 5], ancho=ancho, alto=alto,
                        dspr=dspr, spr_a=mem[b + 10], checks=mem[b + 18], mirada=mem[b + 15])
            c.parada(pend['ret'], sale)

        def sale(c):
            if 'ret' not in pend or c.m.sp != pend['sp']: return
            c.quita_parada(pend['ret'])
            p = pend
            m0 = bytes(mem[0:0x10000])
            fa = w16(m0, p['dspr'] + 2 * p['spr_a'])
            if not (p['checks'] & CHECK_SIM) and p['mirada'] in (1, 2): fa += graf.offset
            pens = frame_pens(m0, fa, p['ancho'], p['alto'])
            ok = True
            for l in range(p['alto']):
                yy = p['y'] + l
                if yy >= 128: break
                a = 0xC000 + (yy >> 3) * 64 + (yy & 7) * 0x800 + p['x']
                for bb in range(p['ancho']):
                    for k in range(2):
                        pp = pens[l, 2 * bb + k]
                        if pp and LUT[mem[a + bb]][k] != pp: ok = False
            res[0] += ok; res[1] += 1
            pend.clear()

        cpc.parada('Imprime_Sprite_Pantalla', entra)
        for _ in range(300):
            mem[sym['SPRITE0_INT']] &= 0xF7
            cpc.run_frame()
    return res


def main():
    mem, sym = memoria()
    graf = Graficos(mem, sym)
    tipos = {v: k for k, v in sym.items() if k.startswith('TIPO_')}

    # animaciones de la piedra (fijas, ids 0 y 1) y de cada tipo portado (según su cabecera)
    graf.anim('DSPR_PIEDRA', 6, 16, 1, True)
    graf.anim('DSPR_PIEDRA_FIN', 6, 16, 26, True)
    for n in ('DSPR_GOTA_INI', 'DSPR_GOTA', 'DSPR_GOTA_FIN'):      # gota: 2x8 bytes, ids 2, 3 y 4
        graf.anim(n, 2, 8, {'DSPR_GOTA_INI': 3, 'DSPR_GOTA': 1, 'DSPR_GOTA_FIN': 11}[n], True)
    for n, e in (('DSPR_FLECHA_INI', 4), ('DSPR_FLECHA_MOV', 1), ('DSPR_FLECHA_FIN', 2)):   # flecha: 4x16, ids 5, 6 y 7
        graf.anim(n, 4, 16, e, False)
    anim_tipo = {'TIPO_PIEDRA': 0, 'TIPO_GOTA': 2, 'TIPO_FLECHA_DERECHA': 5, 'TIPO_FLECHA_IZQUIERDA': 5}
    claves = {(sym['DSPR_PIEDRA'], 6, 16), (sym['DSPR_PIEDRA_FIN'], 6, 16)}
    claves |= {(sym[n], 2, 8) for n in ('DSPR_GOTA_INI', 'DSPR_GOTA', 'DSPR_GOTA_FIN')}
    claves |= {(sym[n], 4, 16) for n in ('DSPR_FLECHA_INI', 'DSPR_FLECHA_MOV', 'DSPR_FLECHA_FIN')}
    for nombre in TIPOS:
        if nombre in ('TIPO_PIEDRA', 'TIPO_GOTA', 'TIPO_FLECHA_DERECHA', 'TIPO_FLECHA_IZQUIERDA'): continue
        t = sym[nombre]
        cab0, cab1 = mem[t], mem[t + 1]
        ancho, alto, spr = cab0 >> 5, cab0 & 31, cab1 >> 4
        dspr = w16(mem, t + 2)
        dn = [k for k, v in sym.items() if v == dspr and k.startswith('DSPR_')][0]
        anim_tipo[nombre] = graf.anim(dn, ancho, alto, spr + 1, bool(((cab1 & 3) << 6) & CHECK_SIM))
        claves.add((dspr, ancho, alto))

    defs, ini, num = [], [0] * 56, [0] * 56
    for n in [0] + PANTALLAS_JUEGO:            # 0 = PANTALLA_MENU (título: dos gotas)
        p = pinta_pantalla(mem, sym, n)
        assert len(p.malos) <= 6, 'pantalla %d: %d enemigos' % (n, len(p.malos))
        ini[n], num[n] = len(defs), len(p.malos)
        for y, x, idesp, icad, t in p.malos:
            nombre = tipos.get(t, '?')
            cab0, cab1 = mem[t], mem[t + 1]
            defs.append((y, x, idesp, icad, cab0 >> 5, cab0 & 31, cab1 >> 4, (cab1 >> 2) & 3, (cab1 & 3) << 6,
                         TIPOS.get(nombre, 'UPD_NADA'), anim_tipo.get(nombre, 0), nombre))
    print('enemigos: %d en %d pantallas; portados: %d' % (len(defs), sum(1 for x in num if x),
          sum(1 for d in defs if d[9] != 'UPD_NADA')))

    # tiles de cada fotograma
    tiles, off, fw, fh, foff, pens_f = [], 0, [], [], [], []
    for a, ancho, alto in graf.frames:
        pens = frame_pens(mem, a, ancho, alto)
        pens_f.append(pens)
        ts = tiles_sprite(pens)
        foff.append(off // 8); fw.append(ancho // 2); fh.append(alto // 8)      # off en palabras (8 por tile)
        tiles += ts; off += len(ts)
    print('fotogramas: %d, tiles: %d, animaciones: %d' % (len(graf.frames), off // 8, len(graf.anims)))
    assert len(graf.frames) < 256

    # vista previa de los fotogramas (16 por fila)
    a = sym['TINTAS_JUEGO']
    pal = [color_md(HW[0x40 | (v & 31)]) for v in mem[a + 1:a + 17]]
    rgb = np.array([rgb_de_md(c) for c in pal], np.uint8)
    cols, celdas = 16, []
    for pens in pens_f:
        c = np.zeros((16, 12), np.uint8); c[:pens.shape[0], :pens.shape[1]] = pens
        celdas.append(np.repeat(c, 2, axis=1))
    while len(celdas) % cols: celdas.append(np.zeros((16, 24), np.uint8))
    previa = np.concatenate([np.concatenate(celdas[i:i + cols], 1) for i in range(0, len(celdas), cols)], 0)
    img = rgb[previa]; img[previa == 0] = (40, 40, 40)
    os.makedirs(PREVIA, exist_ok=True)
    Image.fromarray(img).resize((img.shape[1] * 2, img.shape[0] * 2), Image.NEAREST).save(os.path.join(PREVIA, 'malos.png'))

    iguales, total = comprueba(sym, graf, claves)
    print('comprobación en el emulador: %d de %d dibujos de enemigos portados iguales' % (iguales, total))

    anim_ini, anim_der, anim_izq = [], [], []
    for (nombre, ancho, alto, entradas, sim, der, izq) in graf.anims:
        anim_ini.append(len(anim_der)); anim_der += der; anim_izq += izq
    anim_ini.append(len(anim_der))
    with open(os.path.join(SRC, 'malos_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_malos.py: no editar (datos del original, fuera de git)\n')
        f.write('#pragma once\n#include "malos.h"\n\n')
        f.write('#define ANIM_PIEDRA 0\n#define ANIM_PIEDRA_FIN 1\n')
        f.write('#define ANIM_GOTA_INI 2\n#define ANIM_GOTA 3\n#define ANIM_GOTA_FIN 4\n')
        f.write('#define ANIM_FLECHA_INI 5\n#define ANIM_FLECHA_MOV 6\n#define ANIM_FLECHA_FIN 7\n')
        f.write('#define MALOS_ANIMS %d\n#define MALOS_FRAMES %d\n#define MALOS_TILE_COUNT %d\n\n'
                % (len(graf.anims), len(graf.frames), off // 8))
        f.write('extern const MaloDef malos_def[];\n')
        f.write('extern const u8 malos_ini[56], malos_num[56];     // por número de pantalla del original\n')
        f.write('extern const u32 malos_tiles[MALOS_TILE_COUNT * 8];\n')
        f.write('extern const u16 malo_frame_tile[MALOS_FRAMES];   // primer tile del fotograma\n')
        f.write('extern const u8 malo_frame_w[MALOS_FRAMES], malo_frame_h[MALOS_FRAMES];   // en tiles\n')
        f.write('extern const u16 anim_ini[MALOS_ANIMS + 1];       // primera entrada de cada animación\n')
        f.write('extern const u8 anim_der[%d], anim_izq[%d];       // fotograma de cada paso, a la derecha / izquierda\n'
                % (len(anim_der), len(anim_izq)))
    with open(os.path.join(SRC, 'malos_data.c'), 'w', encoding='utf-8') as f:
        f.write('// Generado por tools/export_md_malos.py: no editar (datos del original, fuera de git)\n')
        f.write('#include "malos_data.h"\n\n')
        f.write('// Y, X, IDESP, ICAD, ANCHO, ALTO, SPR, MIRADA, CHECKS, _UPD, animación\n')
        f.write('const MaloDef malos_def[] = {\n')
        for d in defs: f.write('    {%d, %d, %d, %d, %d, %d, %d, %d, %d, %s, %d},   // %s\n' % d)
        f.write('    {0, 0, 0, 0, 0, 0, 0, 0, 0, UPD_NADA, 0}\n};\n')
        f.write('const u8 malos_ini[56] = {%s};\n' % ','.join(map(str, ini)))
        f.write('const u8 malos_num[56] = {%s};\n\n' % ','.join(map(str, num)))
        f.write('const u32 malos_tiles[MALOS_TILE_COUNT * 8] = {\n')
        for i in range(0, len(tiles), 8): f.write('    %s,\n' % ','.join('0x%08X' % w for w in tiles[i:i + 8]))
        f.write('};\n')
        f.write('const u16 malo_frame_tile[MALOS_FRAMES] = {%s};\n' % ','.join(map(str, foff)))
        f.write('const u8 malo_frame_w[MALOS_FRAMES] = {%s};\n' % ','.join(map(str, fw)))
        f.write('const u8 malo_frame_h[MALOS_FRAMES] = {%s};\n' % ','.join(map(str, fh)))
        f.write('const u16 anim_ini[MALOS_ANIMS + 1] = {%s};\n' % ','.join(map(str, anim_ini)))
        f.write('const u8 anim_der[%d] = {%s};\n' % (len(anim_der), ','.join(map(str, anim_der))))
        f.write('const u8 anim_izq[%d] = {%s};\n' % (len(anim_izq), ','.join(map(str, anim_izq))))
    print('escrito md/src/malos_data.c/.h')


if __name__ == '__main__':
    main()
