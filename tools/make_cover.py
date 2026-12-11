"""Portada completa de Profanation 2 MD a partir de la carátula original de 4MHz (images/Profanation2.jpg, 2916x4096).

Añade el «MD» de make_itchio_art.py (mismo estilo que el logo PROFANATION 2) en el hueco oscuro bajo el título,
y el logo de Kapitostes (OPA_SMS/KAP_LOGO/kap-logo-transparent-512.png) más pequeño que el de 4MHz, a su derecha
en la esquina inferior izquierda. El chip del logo es transparente por dentro: se rellena de negro como en la
pantalla de presentación de la ROM para que las letras se lean sobre el fondo claro.
Uso: python tools/make_cover.py   (escribe itchio/caratula_md.png y itchio/caratula_md_1024.png)
"""
import os
import sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_itchio_art import md_logo  # noqa: E402

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
ORIGEN = os.path.join(RAIZ, 'images', 'Profanation2.jpg')
KAP = r'C:\@MIS PROYECTOS\OPA_SMS\KAP_LOGO\kap-logo-transparent-512.png'
SALIDA = os.path.join(RAIZ, 'itchio')

# Medidas sobre la carátula de 2916x4096
MD_CENTRO_X, MD_Y, MD_ALTO = 1458, 540, 360          # como la portada de itch.io (315, 118, 78 sobre 630 de ancho)
MHZ_DERECHA, MHZ_ABAJO, MHZ_ALTO = 665, 4025, 225     # caja del logo de 4MHz en la carátula
KAP_ALTO = 165                                         # más pequeño que el de 4MHz
KAP_SEPARACION = 50


def kap_logo(alto):
    """Logo KAP con el interior del chip en negro y una sombra suave, a `alto` píxeles."""
    src = Image.open(KAP).convert('RGBA')
    src = src.crop(src.getbbox())
    # interior del chip (dentro del marco verde exterior): negro detrás del dibujo
    fondo = Image.new('RGBA', src.size, (0, 0, 0, 0))
    w, h = src.size
    ImageDraw.Draw(fondo).rectangle((round(w * 0.16), round(h * 0.03), round(w * 0.84), round(h * 0.97)),
                                    fill=(0, 0, 0, 255))
    fondo.alpha_composite(src)
    ancho = round(alto * w / h)
    logo = fondo.resize((ancho, alto), Image.LANCZOS)

    pad = 12
    capa = Image.new('RGBA', (ancho + 2 * pad, alto + 2 * pad), (0, 0, 0, 0))
    alfa = Image.new('L', capa.size, 0)
    alfa.paste(logo.getchannel('A'), (pad, pad))
    sombra = ImageChops.offset(alfa, 5, 5).filter(ImageFilter.GaussianBlur(4)).point(lambda v: v * 150 // 255)
    capa.paste(Image.new('RGBA', capa.size, (0, 0, 0, 255)), mask=sombra)
    capa.alpha_composite(logo, (pad, pad))
    return capa, pad


def main():
    base = Image.open(ORIGEN).convert('RGBA')

    md = md_logo(MD_ALTO)
    base.alpha_composite(md, (MD_CENTRO_X - md.width // 2, MD_Y))

    kap, pad = kap_logo(KAP_ALTO)
    base.alpha_composite(kap, (MHZ_DERECHA + KAP_SEPARACION - pad, MHZ_ABAJO - KAP_ALTO - pad))

    final = base.convert('RGB')
    final.save(os.path.join(SALIDA, 'caratula_md.png'))
    final.resize((729, 1024), Image.LANCZOS).save(os.path.join(SALIDA, 'caratula_md_1024.png'))


if __name__ == '__main__':
    main()
