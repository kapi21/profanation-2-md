"""Pantallas de presentación al encender (extra de la MD, como en OPA) -> md/src/splash_data.c/.h (fuera de git).

1) Logo de Kapitostes (OPA_SMS/KAP_LOGO/kap-logo-transparent-512.png) y debajo «PRESENTA».
2) «UN JUEGO DE» y el logo de 4MHz (OPA_SMS/4MHz-PressKit/4MHz Logotype/PNG/4mhz-logotype-color-inverse-A.png).
Los logos se leen sin tocarlos (son de OPA_SMS) y se pasan a tiles de MD con una paleta (PAL0) como en
OPA_SMS/tools/export_md_splash.py. Los textos no van en la imagen: los escribe md/src/menus.c con la tipografía del juego
(textos.c, en el idioma elegido) en el plano A, en la fila SPLASH_FILA_TEXTO de cada pantalla.

3) Pantalla de carga del disco original (SCREEN.SCR de games/Profanation 2-Español.dsk, modo 0 del CPC, 160x200, de Sad1942):
se decodifica con su propia paleta (las 16 tintas van en el propio fichero, a partir de #C7D1 en la memoria del CPC), cada
pixel de modo 0 pasa a 2 de ancho (320x200, H40: es la única pantalla que cambia la MD a 40 columnas) y el «MD» se dibuja sobre el
hueco negro encima del logo con las letras del logo PROFANATION 2 (glifos de logo_md.py, degradado del palo de la «F»).

Pantalla H32: 256x224 = 32x28 tiles (la de carga, H40: 320x224 = 40x28). El tile 0 de cada pantalla es el vacío (negro).

Uso:  py -3.11 tools/export_md_splash.py
"""
import os
import sys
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
DSK = os.path.join(RAIZ, 'games', 'Profanation 2-Español.dsk')      # la pantalla es la misma en el disco inglés
FILA_SIN_TEXTO = 255
MD_NIVELES = np.array([0, 36, 73, 109, 146, 182, 219, 255])         # como export_md_room.color_md
sys.path.insert(0, os.path.join(OPA, 'tools'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))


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
    for ty in range(idx.shape[0] // 8):
        for tx in range(idx.shape[1] // 8):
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


def tinta_a_rgb(n):
    """Número de tinta del firmware (0-26) -> RGB: 9*verde + 3*rojo + azul, con niveles 0/128/255."""
    g, r, b = n // 9, (n // 3) % 3, n % 3
    return tuple((0, 128, 255)[v] for v in (r, g, b))


def color_md(rgb):
    r, g, b = (int(np.abs(MD_NIVELES - v).argmin()) for v in rgb)
    return (b << 9) | (g << 5) | (r << 1)


def pens_carga():
    """SCREEN.SCR -> (pens 200x160 de modo 0, 16 tintas del firmware). En #C7D0 lleva un programa que pone el modo (byte en
    #D7D0 = desplazamiento #17D0) y las 16 tintas (a partir de #17D1) con SCR SET INK."""
    import dsk_extract
    ficheros = {n: dsk_extract.amsdos(d)[0] for n, d in dsk_extract.files(dsk_extract.read_dsk(DSK))}
    scr = np.frombuffer(ficheros['SCREEN.SCR'], np.uint8)
    assert scr[0x17D0] == 0, 'la pantalla de carga no es de modo 0'
    tintas = [int(v) for v in scr[0x17D1:0x17D1 + 16]]
    mem = np.zeros(16384, np.uint8)
    mem[:len(scr)] = scr
    pens = np.zeros((200, 160), np.uint8)
    for y in range(200):
        base = (y % 8) * 0x800 + (y // 8) * 80
        b = mem[base:base + 80].astype(np.uint16)
        pens[y, 0::2] = ((b >> 7) & 1) | (((b >> 3) & 1) << 1) | (((b >> 5) & 1) << 2) | (((b >> 1) & 1) << 3)
        pens[y, 1::2] = ((b >> 6) & 1) | (((b >> 2) & 1) << 1) | (((b >> 4) & 1) << 2) | ((b & 1) << 3)
    return pens, tintas


# «MD» sobre el hueco negro que hay encima de las letras del logo (entre la barra de la P y la N): 19 de ancho (9 + 2 + 8) y
# 13 de alto, centrado en la columna 82. El degradado sale del palo izquierdo de la «F» (columnas 54-55, filas 21-33).
MD_X, MD_Y = 73, 3
PALO_X, PALO_Y = 54, 21


def pon_md_carga(pens):
    import logo_md
    grad = pens[PALO_Y:PALO_Y + 13, PALO_X:PALO_X + 2].copy()
    assert grad.any(axis=1).all(), 'el palo de la F no está donde se esperaba'
    assert not pens[MD_Y - 1:MD_Y + 14, MD_X - 2:MD_X + 21].any(), 'el hueco del logo no está vacío'
    r = pens.copy()
    for f, (m, d) in enumerate(zip(logo_md.M13, logo_md.D13)):
        for c, ch in enumerate(m + '..' + d):
            if ch == '#': r[MD_Y + f, MD_X + c] = grad[f][c % 2] or grad[f][1 - c % 2]
    return r


def pantalla_carga():
    pens, tintas = pens_carga()
    pens = pon_md_carga(pens)
    dobles = np.repeat(pens, 2, axis=1)                        # 320x200: cada pixel de modo 0, 2 de ancho
    idx = np.zeros((224, 320), np.uint8)
    idx[8:208, :] = dobles                                     # 1 fila de tiles arriba y 2 abajo
    pal = [color_md(tinta_a_rgb(t)) for t in tintas]
    return idx, pal


def main():
    pantallas = []                      # (índices de color 224 x ancho, paleta, fila del texto, ancho en tiles)
    for (img, fila), pal in ((pantalla_kap(), PAL_KAP), (pantalla_4mhz(), PAL_4MHZ)):
        pantallas.append((cuantiza(img, pal), pal, fila, 32))
    idx, pal = pantalla_carga()
    pantallas.append((idx, pal, FILA_SIN_TEXTO, 40))
    c = ['// Generado por tools/export_md_splash.py: no editar (logos de OPA_SMS y disco original, fuera de git)', '#include "splash_data.h"']
    h = ['// Generado por tools/export_md_splash.py: no editar (logos de OPA_SMS y disco original, fuera de git)', '#pragma once',
         '#include <genesis.h>',
         'typedef struct { const u32 *tiles; u16 ntiles; const u16 *map; const u16 *pal; u8 filaTexto; u8 ancho; } SplashDef;',
         '// map: ancho x 28, índice de tile (0 = vacío); ancho: 32 (H32) o 40 (H40, la de carga);',
         '// filaTexto: fila de tiles del texto (PRESENTA / UN JUEGO DE), o 255 si no lleva texto',
         '#define SPLASH_SIN_TEXTO %d' % FILA_SIN_TEXTO,
         '#define NUM_SPLASH %d' % len(pantallas), 'extern const SplashDef splashes[NUM_SPLASH];']
    previa = []
    for n, (idx, pal, fila, ancho) in enumerate(pantallas):
        tiles, mapa = a_tiles(idx)
        print('pantalla %d: %d tiles, %d colores, %d columnas, texto en la fila %s' %
              (n + 1, len(tiles), len(pal), ancho, 'ninguna' if fila == FILA_SIN_TEXTO else fila))
        assert len(tiles) < 1200, 'no caben en MENU_TILE_MAX (vram.h)'
        c.append('static const u16 sp_pal%d[16] = {%s};' % (n, ','.join('0x%04X' % v for v in (pal + [0] * 16)[:16])))
        c.append('static const u32 sp_til%d[%d] = {' % (n, len(tiles) * 8))
        for t in tiles:
            c.append('    ' + ','.join('0x%08X' % int(''.join('%X' % v for v in fila_t), 16) for fila_t in t) + ',')
        c.append('};')
        c.append('static const u16 sp_map%d[%d] = {%s};' % (n, len(mapa), ','.join(str(v) for v in mapa)))
        c.append('#define SP_N%d %d\n#define SP_F%d %d\n#define SP_A%d %d' % (n, len(tiles), n, fila, n, ancho))
        rgb = np.array([md_rgb(v) for v in pal], np.uint8)[idx]
        if fila != FILA_SIN_TEXTO: rgb[fila * 8:fila * 8 + 8, 64:192] = (255, 128, 0)      # dónde va el texto
        previa.append(rgb)
    c.append('const SplashDef splashes[NUM_SPLASH] = {')
    for n in range(len(pantallas)):
        c.append('    { sp_til%d, SP_N%d, sp_map%d, sp_pal%d, SP_F%d, SP_A%d },' % (n, n, n, n, n, n))
    c.append('};')
    open(os.path.join(SRC, 'splash_data.c'), 'w', encoding='utf-8').write('\n'.join(c) + '\n')
    open(os.path.join(SRC, 'splash_data.h'), 'w', encoding='utf-8').write('\n'.join(h) + '\n')
    os.makedirs(PREVIA, exist_ok=True)
    for n, nombre in enumerate(('splash_kap.png', 'splash_4mhz.png', 'splash_carga.png')):
        a = previa[n]
        Image.fromarray(a).resize((a.shape[1] * 2, a.shape[0] * 2), Image.NEAREST).save(os.path.join(PREVIA, nombre))
    print('escrito md/src/splash_data.c/.h; vista previa ref/out/md_previa/splash_*.png')


if __name__ == '__main__':
    main()
