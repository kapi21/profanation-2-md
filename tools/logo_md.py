"""«MD» del port (extra de la Mega Drive) con el aspecto de las letras pequeñas del logo PROFANATION 2, que no tiene ni M
ni D. Se pinta sobre las tintas del original (líneas x 128 píxeles de modo 0) que usan export_md_menu.py (título) y
export_md_marcador.py (marcador): colores de cada línea copiados del palo izquierdo de la primera «a» del logo y un canto
azul oscuro a la izquierda de cada trazo.
"""
import numpy as np
from cpc import HW

LOGO_A_X = 46           # las dos columnas del palo de la «a»
LOGO_A_ALTO = 13        # alto de las letras pequeñas
MD_X = 55               # columna del CPC donde empieza (centrado: 19 columnas en 128)

M13 = ['##.....##', '###...###', '####.####', '##.###.##', '##..#..##'] + ['##.....##'] * 8
D13 = ['######..', '#######.', '##...###'] + ['##....##'] * 7 + ['##...###', '#######.', '######..']
M9 = ['##.....##', '###...###', '####.####', '##.###.##', '##..#..##'] + ['##.....##'] * 4
D9 = ['######..', '#######.', '##...###', '##....##', '##....##', '##....##', '##...###', '#######.', '######..']


def pon_md(pens, tintas, y, y_logo, alto):
    """Pinta «MD» (alto 13 o 9 líneas) desde la línea y. y_logo: línea donde empiezan las letras pequeñas del logo;
    tintas: los 16 colores hardware (para buscar el azul oscuro del canto). Devuelve una copia."""
    m, d = (M13, D13) if alto == 13 else (M9, D9)
    grad = pens[y_logo:y_logo + LOGO_A_ALTO, LOGO_A_X:LOGO_A_X + 2].copy()
    assert grad.any(axis=1).all(), 'la «a» del logo no está donde se esperaba'
    canto = int(np.argmin([sum((a - b) ** 2 for a, b in zip(HW[t], (0, 0, 128))) for t in tintas]))
    r = pens.copy()
    for f, fila in enumerate(m_f + '..' + d_f for m_f, d_f in zip(m, d)):
        g = grad[f * (LOGO_A_ALTO - 1) // (alto - 1)]
        for c, ch in enumerate(fila):
            if ch != '#': continue
            r[y + f, MD_X + c] = g[c % 2] or g[1 - c % 2]
            if c == 0 or fila[c - 1] != '#': r[y + f, MD_X + c - 1] = canto
    return r
