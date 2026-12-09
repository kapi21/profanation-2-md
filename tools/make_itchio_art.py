"""Portada (630x500) y banner (960x300) de itch.io para Profanation 2 MD.

Parte de la carátula en alta resolución de 4MHz (images/Profanation2.jpg) y añade «MD» con el estilo
de las letras del logo PROFANATION 2 (que no tiene ni M ni D): trazo grueso y angular, degradado azul →
amarillo y canto azul marino con sombra. Los colores salen del palo de la «P» del logo.
Uso: python tools/make_itchio_art.py   (escribe en itchio/)
"""
import os
from PIL import Image, ImageChops, ImageDraw, ImageFilter

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
ORIGEN = os.path.join(RAIZ, 'images', 'Profanation2.jpg')
SALIDA = os.path.join(RAIZ, 'itchio')

# Colores medidos en el logo (palo izquierdo de la «P»): azul arriba, amarillo abajo, canto marino.
AZUL, MEDIO, AMARILLO, CANTO = (79, 164, 211), (210, 180, 80), (250, 255, 50), (18, 37, 58)

# Letras en una rejilla de 100 de alto. Trazo ~26, esquinas cortadas y alguna muesca, como el logo.
M = [(0, 6), (6, 0), (26, 0), (64, 46), (102, 0), (122, 0), (128, 6), (128, 100), (104, 100), (104, 38),
     (70, 82), (58, 82), (24, 38), (24, 100), (0, 100)]
D_EXT = [(0, 0), (66, 0), (92, 10), (100, 30), (100, 70), (92, 90), (66, 100), (0, 100)]
D_INT = [(26, 24), (58, 24), (74, 32), (74, 68), (58, 76), (26, 76)]
MUESCAS_M = [[(0, 70), (9, 76), (0, 82)], [(128, 30), (119, 36), (128, 42)]]
MUESCAS_D = [[(0, 40), (8, 46), (0, 52)]]
SEPARACION = 12
ANCHO_M, ANCHO_D = 128, 100


def mascara_md(alto, ss=4):
    """Máscara L de «MD» a `alto` píxeles de alto (sin margen), dibujada a ss× y reducida."""
    k = alto * ss / 100
    ancho = int((ANCHO_M + SEPARACION + ANCHO_D) * k) + 1
    img = Image.new('L', (ancho, int(100 * k) + 1), 0)
    d = ImageDraw.Draw(img)

    def pol(puntos, dx, relleno):
        d.polygon([(int((x + dx) * k), int(y * k)) for x, y in puntos], fill=relleno)

    pol(M, 0, 255)
    for m in MUESCAS_M:
        pol(m, 0, 0)
    dx = ANCHO_M + SEPARACION
    pol(D_EXT, dx, 255)
    pol(D_INT, dx, 0)
    for m in MUESCAS_D:
        pol(m, dx, 0)
    return img.resize((ancho // ss, img.height // ss), Image.LANCZOS)


def degradado(w, h):
    img = Image.new('RGB', (w, h))
    px = img.load()
    for y in range(h):
        t = y / max(1, h - 1)
        if t < 0.32:
            a, b, u = AZUL, AZUL, 0
        elif t < 0.5:
            a, b, u = AZUL, MEDIO, (t - 0.32) / 0.18
        else:
            a, b, u = MEDIO, AMARILLO, (t - 0.5) / 0.3 if t < 0.8 else 1
        c = tuple(int(a[i] + (b[i] - a[i]) * u) for i in range(3))
        for x in range(w):
            px[x, y] = c
    return img


def md_logo(alto):
    """«MD» RGBA con el estilo del logo: relleno degradado, brillo en el borde izquierdo y superior, canto marino
    y sombra hacia abajo a la derecha."""
    borde = max(2, round(alto / 14))
    sombra = max(2, round(alto / 10))
    m = mascara_md(alto)
    w, h = m.size
    pad = borde + sombra + 2
    lienzo = (w + 2 * pad, h + 2 * pad)
    mascara = Image.new('L', lienzo, 0)
    mascara.paste(m, (pad, pad))
    grande = mascara.filter(ImageFilter.MaxFilter(2 * borde + 1))
    sombra_m = ImageChops.offset(grande, sombra, sombra).filter(ImageFilter.GaussianBlur(sombra / 3))

    capa = Image.new('RGBA', lienzo, (0, 0, 0, 0))
    capa.paste(Image.new('RGBA', lienzo, (0, 0, 0, 255)), mask=sombra_m.point(lambda v: v * 170 // 255))
    capa.paste(Image.new('RGBA', lienzo, CANTO + (255,)), mask=grande)
    relleno = degradado(*lienzo).convert('RGBA')
    # brillo: el relleno aclarado donde la letra deja de serlo al desplazarla (bordes izquierdo y superior)
    desplazada = ImageChops.offset(mascara, max(1, borde // 2), max(1, borde // 2))
    luz = ImageChops.subtract(mascara, desplazada).filter(ImageFilter.GaussianBlur(0.6))
    claro = Image.new('RGBA', lienzo, (235, 245, 255, 255))
    relleno = Image.composite(claro, relleno, luz.point(lambda v: v * 200 // 255))
    capa.paste(relleno, mask=mascara)
    return capa


def pon_md(imagen, centro_x, y, alto):
    md = md_logo(alto)
    imagen.alpha_composite(md, (centro_x - md.width // 2, y))
    return imagen


def main():
    os.makedirs(SALIDA, exist_ok=True)
    base = Image.open(ORIGEN).convert('RGBA')
    w, h = base.size

    # Portada 630x500: franja superior de la carátula; «MD» en el hueco oscuro bajo el título
    recorte = base.crop((0, 0, w, round(w * 500 / 630)))
    portada = recorte.resize((630, 500), Image.LANCZOS)
    portada = pon_md(portada, 315, 118, 78)
    portada.convert('RGB').save(os.path.join(SALIDA, 'portada_630x500.png'))

    # Banner 960x300: franja del logo, escalada a ancho 960; «MD» en el hueco bajo el subtítulo
    tira = base.crop((0, 0, w, round(w * 300 / 960))).resize((960, 300), Image.LANCZOS)
    tira = pon_md(tira, 480, 176, 78)
    tira.convert('RGB').save(os.path.join(SALIDA, 'banner_960x300.png'))

    # «MD» suelto sobre fondo transparente (para README, GitHub, etc.)
    md_logo(200).save(os.path.join(SALIDA, 'md_logo.png'))


if __name__ == '__main__':
    main()
