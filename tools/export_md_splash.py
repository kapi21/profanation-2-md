"""Pantallas de presentación al encender (extra de la MD, como en OPA) -> md/src/splash_data.c/.h (fuera de git).

1) Logo de Kapitostes (OPA_SMS/KAP_LOGO/kap-logo-transparent-512.png) y debajo «PRESENTA».
2) «UN JUEGO DE» y el logo de 4MHz (OPA_SMS/4MHz-PressKit/4MHz Logotype/PNG/4mhz-logotype-color-inverse-A.png).
Los logos se leen sin tocarlos (son de OPA_SMS) y se pasan a tiles de MD con una paleta (PAL0) como en
OPA_SMS/tools/export_md_splash.py. Los textos no van en la imagen: los escribe md/src/menus.c con la tipografía del juego
(textos.c, en el idioma elegido) en el plano A, en la fila SPLASH_FILA_TEXTO de cada pantalla.

Pantalla H32: 256x224 = 32x28 tiles. El tile 0 de cada pantalla es el vacío (negro).

Uso:  py -3.11 tools/export_md_splash.py
"""
import os
import numpy as np
from PIL import Image

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OPA = r'C:\@MIS PROYECTOS\OPA_SMS'
SRC = os.path.join(RAIZ, 'md', 'src')
PREVIA = os.path.join(RAIZ, 'ref', 'out', 'md_previa')
KAP = os.path.join(OPA, 'KAP_LOGO', 'kap-logo-transparent-512.png')
MHZ = os.path.join(OPA, '4MHz-PressKit', '4MHz Logotype', 'PNG', '4mhz-logotype-color-inverse-A.png')
W, H = 256, 224
# Paletas de OPA (export_md_splash.py): verde fósforo y blancos del KAP; blanco y barras RGB de 4MHz, con tonos intermedios
PAL_KAP = [0x0000, 0x000E, 0x0008, 0x008E, 0x00EE, 0x06E0, 0x0260, 0x04A0, 0x0EEE, 0x0AAA, 0x0666, 0x0222]
PAL_4MHZ = [0x0000, 0x000E, 0x0008, 0x008E, 0x00EE, 0x0EEE, 0x0AAA, 0x0666, 0x0222, 0x00E0, 0x0060, 0x0E60, 0x0820,
            0x0004, 0x0444]
HUECO = 16          # píxeles entre el logo y el texto


def logo(path, ancho):
    src = Image.open(path).convert('RGBA')
    src = src.crop(src.getbbox())
    alto = round(ancho * src.size[1] / src.size[0])
    im = src.resize((ancho, alto), Image.LANCZOS)
    fondo = Image.new('RGBA', im.size, (0, 0, 0, 255))
    fondo.alpha_composite(im)
    return np.array(fondo.convert('RGB'))


def md_rgb(c): return ((c & 0xE) * 255 // 14, ((c >> 4) & 0xE) * 255 // 14, ((c >> 8) & 0xE) * 255 // 14)


def cuantiza(img, pal):
    cols = np.array([md_rgb(c) for c in pal], np.float32)
    d = ((img[:, :, None, :].astype(np.float32) - cols[None, None]) ** 2).sum(-1)
    return d.argmin(-1).astype(np.uint8)


def a_tiles(idx):
    tiles, mapa, vistos = [np.zeros((8, 8), np.uint8)], [], {bytes(64): 0}
    for ty in range(H // 8):
        for tx in range(W // 8):
            t = idx[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
            k = t.tobytes()
            if k not in vistos: vistos[k] = len(tiles); tiles.append(t)
            mapa.append(vistos[k])
    return tiles, mapa


def pantalla_kap():
    img = np.zeros((H, W, 3), np.uint8)
    l = logo(KAP, 144)
    h = l.shape[0]
    top = (H - (h + HUECO + 8)) // 2 // 8 * 8
    x = (W - l.shape[1]) // 2
    img[top:top + h, x:x + l.shape[1]] = l
    return img, (top + h + HUECO + 7) // 8


def pantalla_4mhz():
    img = np.zeros((H, W, 3), np.uint8)
    l = logo(MHZ, 160)
    h = l.shape[0]
    top = (H - (8 + HUECO + h)) // 2 // 8 * 8
    x = (W - l.shape[1]) // 2
    img[top + 8 + HUECO:top + 8 + HUECO + h, x:x + l.shape[1]] = l
    return img, top // 8


def main():
    pantallas = [(pantalla_kap(), PAL_KAP), (pantalla_4mhz(), PAL_4MHZ)]
    c = ['// Generado por tools/export_md_splash.py: no editar (logos de OPA_SMS, fuera de git)', '#include "splash_data.h"']
    h = ['// Generado por tools/export_md_splash.py: no editar (logos de OPA_SMS, fuera de git)', '#pragma once',
         '#include <genesis.h>',
         'typedef struct { const u32 *tiles; u16 ntiles; const u16 *map; const u16 *pal; u8 filaTexto; } SplashDef;',
         '// map: 32x28, índice de tile (0 = vacío); filaTexto: fila de tiles del texto (PRESENTA / UN JUEGO DE)',
         '#define NUM_SPLASH %d' % len(pantallas), 'extern const SplashDef splashes[NUM_SPLASH];']
    previa = []
    for n, ((img, fila), pal) in enumerate(pantallas):
        idx = cuantiza(img, pal)
        tiles, mapa = a_tiles(idx)
        print('pantalla %d: %d tiles, %d colores, texto en la fila %d' % (n + 1, len(tiles), len(pal), fila))
        c.append('static const u16 sp_pal%d[16] = {%s};' % (n, ','.join('0x%04X' % v for v in (pal + [0] * 16)[:16])))
        c.append('static const u32 sp_til%d[%d] = {' % (n, len(tiles) * 8))
        for t in tiles:
            c.append('    ' + ','.join('0x%08X' % int(''.join('%X' % v for v in fila_t), 16) for fila_t in t) + ',')
        c.append('};')
        c.append('static const u16 sp_map%d[%d] = {%s};' % (n, len(mapa), ','.join(str(v) for v in mapa)))
        c.append('#define SP_N%d %d\n#define SP_F%d %d' % (n, len(tiles), n, fila))
        rgb = np.array([md_rgb(v) for v in pal], np.uint8)[idx]
        rgb[fila * 8:fila * 8 + 8, 64:192] = (255, 128, 0)      # dónde va el texto
        previa.append(rgb)
    c.append('const SplashDef splashes[NUM_SPLASH] = {')
    for n in range(len(pantallas)):
        c.append('    { sp_til%d, SP_N%d, sp_map%d, sp_pal%d, SP_F%d },' % (n, n, n, n, n))
    c.append('};')
    open(os.path.join(SRC, 'splash_data.c'), 'w', encoding='utf-8').write('\n'.join(c) + '\n')
    open(os.path.join(SRC, 'splash_data.h'), 'w', encoding='utf-8').write('\n'.join(h) + '\n')
    os.makedirs(PREVIA, exist_ok=True)
    for n, nombre in enumerate(('splash_kap.png', 'splash_4mhz.png')):
        Image.fromarray(previa[n]).resize((W * 2, H * 2), Image.NEAREST).save(os.path.join(PREVIA, nombre))
    print('escrito md/src/splash_data.c/.h; vista previa ref/out/md_previa/splash_*.png')


if __name__ == '__main__':
    main()
