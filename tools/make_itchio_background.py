"""Fondo (Edit theme -> Background) de la página de itch.io de Profanation 2 MD.

itch.io centra la página en una columna de 960 px: del fondo solo se ven los laterales. Por eso se
separan las dos mitades de la carátula de 4MHz (images/Profanation2.jpg) y cada estatua va a su lado;
el centro, que tapa la página, es el color de fondo del tema. Se recorta el título arriba y los logos
abajo, se oscurece para que no compita con el texto y se funde con el color del tema por el centro y
por abajo (para que la página pueda ser más larga que la imagen).
Uso: python tools/make_itchio_background.py   (escribe itchio/fondo_1920x1200.png y
la maqueta (ruta en la variable MAQUETA, por defecto itchio/fondo_maqueta.png) con la columna de la página dibujada encima, solo para revisar)
"""
import os
import numpy as np
from PIL import Image

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
ORIGEN = os.path.join(RAIZ, 'images', 'Profanation2.jpg')
SALIDA = os.path.join(RAIZ, 'itchio')

W, H = 1920, 1200
COLUMNA = 960                        # ancho de la página de itch.io
FONDO = (11, 15, 26)                 # #0b0f1a, color de fondo del tema (LEEME_itchio.md)
RECORTE_Y = (0.2, 0.9)               # sin el título ni sus esferas (arriba) ni los logos de 4MHz y LordFred (abajo)
BRILLO = 0.62
MAQUETA = os.environ.get('MAQUETA', os.path.join(SALIDA, 'fondo_maqueta.png'))


def main():
    src = Image.open(ORIGEN).convert('RGB')
    w, h = src.size
    src = src.crop((0, round(h * RECORTE_Y[0]), w, round(h * RECORTE_Y[1])))
    ancho = round(src.width * H / src.height)
    src = src.resize((ancho, H), Image.LANCZOS)
    mitad = ancho // 2

    lienzo = Image.new('RGB', (W, H), FONDO)
    lienzo.paste(src.crop((0, 0, mitad, H)), (0, 0))
    lienzo.paste(src.crop((mitad, 0, ancho, H)), (W - (ancho - mitad), 0))

    img = np.asarray(lienzo, np.float32) * BRILLO
    fondo = np.array(FONDO, np.float32)
    # fundido hacia el centro: opaco en los laterales, color del tema desde el borde de la ilustración
    x = np.arange(W, dtype=np.float32)
    dist = np.abs(x - W / 2)                                    # 0 en el centro
    borde_ilustr = W / 2 - mitad                                # donde acaba cada mitad
    t = np.clip((dist - borde_ilustr) / 260.0, 0, 1)            # 0 en el corte, 1 a 260 px hacia fuera
    t = t * t * (3 - 2 * t)
    # fundido por abajo (el último 30 %) y por arriba (el primer 6 %) hacia el color del tema
    y = np.arange(H, dtype=np.float32) / (H - 1)
    u = np.clip(np.minimum((1 - y) / 0.3, y / 0.06), 0, 1)
    u = u * u * (3 - 2 * u)
    a = t[None, :] * u[:, None]
    img = img * a[..., None] + fondo * (1 - a[..., None])
    out = Image.fromarray(img.clip(0, 255).astype(np.uint8))
    out.save(os.path.join(SALIDA, 'fondo_1920x1200.png'))

    # maqueta para revisar: la columna de la página encima
    maqueta = out.copy()
    x0 = (W - COLUMNA) // 2
    maqueta.paste(Image.new('RGB', (COLUMNA, H - 40), (22, 27, 40)), (x0, 40))
    banner = Image.open(os.path.join(SALIDA, 'banner_960x300.png')).convert('RGB')
    maqueta.paste(banner, (x0, 40))
    maqueta.resize((W // 2, H // 2), Image.LANCZOS).save(MAQUETA)


if __name__ == '__main__':
    main()
