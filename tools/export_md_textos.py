"""Textos del original (H DataSup.asm, español e inglés) -> md/src/textos_data.c/.h (fuera de git: son del original).

Se leen las etiquetas de TEXTOS en las dos ramas de `If Espanol` / `else` y se pasan a cadenas de C con la codificación de
md/src/textos.c (la de FUENTE en tools/export_md_marcador.py): letras normales en minúscula, mayúsculas de dibujo T_MA..T_MS
en mayúscula, { | } = T_A T_O T_U, ~ = T_ENIE, ! = T_EXCLAMACION, T_0..T_9 dígitos, . , - ? y espacio.

Uso:  py -3.11 tools/export_md_textos.py
"""
import os, re

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FUENTE = os.path.join(RAIZ, 'original', 'Source-English-Spanish', 'Source-English-Spanish', 'H DataSup.asm')
SRC = os.path.join(RAIZ, 'md', 'src')
TEXTOS = {'Texto_Marcador': 'tx_creditos', 'Texto_NuevoMenu': 'tx_elige_zona'}
SIMBOLOS = {'T_MA': 'A', 'T_ME': 'E', 'T_MP': 'P', 'T_MR': 'R', 'T_MS': 'S', 'T_A': '{', 'T_O': '|', 'T_U': '}',
            'T_ENIE': '~', 'T_PUNTO': '.', 'T_COMA': ',', 'T_GUION': '-', 'T_EXCLAMACION': '!', 'T_INTERROGACION': '?',
            'T_ESPACIO': ' '}
SIMBOLOS.update({'T_%d' % d: str(d) for d in range(10)})


def ramas():
    """Líneas de la rama española y de la inglesa."""
    lineas = open(FUENTE, encoding='latin-1').read().splitlines()
    es, en, rama = [], [], None
    for l in lineas:
        t = l.strip().lower()
        if t.startswith('if espanol'): rama = es; continue
        if t == 'else': rama = en; continue
        if t == 'endif': rama = None; continue
        if rama is not None: rama.append(l)
    return es, en


def texto(lineas, etiqueta):
    """Cadena codificada de una etiqueta: sus DM hasta el 255."""
    res, dentro = '', False
    for l in lineas:
        l = l.split(';')[0]
        m = re.match(r'\s*(\w+)?\s*DM\s+(.*)$', l, re.I)
        if not m: continue
        if m.group(1):
            if dentro: break
            dentro = m.group(1) == etiqueta
        if not dentro: continue
        for item in re.findall(r'"[^"]*"|[^,\s]+', m.group(2)):
            if item.startswith('"'): res += item[1:-1].lower()
            elif item == '255': return res
            else: res += SIMBOLOS[item]
    raise ValueError('sin 255: %s' % etiqueta)


def main():
    es, en = ramas()
    with open(os.path.join(SRC, 'textos_data.h'), 'w', encoding='utf-8') as h:
        h.write('// Generado por tools/export_md_textos.py: no editar (textos del original, fuera de git)\n#pragma once\n')
        for nombre in TEXTOS.values():
            h.write('extern const char %s_es[];\nextern const char %s_en[];\n' % (nombre, nombre))
    with open(os.path.join(SRC, 'textos_data.c'), 'w', encoding='utf-8') as c:
        c.write('// Generado por tools/export_md_textos.py: no editar (textos del original, fuera de git)\n'
                '#include "textos_data.h"\n\n')
        for etiqueta, nombre in TEXTOS.items():
            for idioma, lineas in (('es', es), ('en', en)):
                t = texto(lineas, etiqueta)
                print('%s (%s): %s' % (etiqueta, idioma, t))
                c.write('const char %s_%s[] = "%s";\n' % (nombre, idioma, t))


if __name__ == '__main__':
    main()
