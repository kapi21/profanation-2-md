"""Textos del original (H DataSup.asm, español e inglés, y H Data.asm, comunes) -> md/src/textos_data.c/.h (fuera de git: son del original).

Se leen las etiquetas de TEXTOS en las dos ramas de `If Espanol` / `else` y se pasan a cadenas de C con la codificación de
md/src/textos.c (la de FUENTE en tools/export_md_marcador.py): letras normales en minúscula, mayúsculas de dibujo T_MA..T_MS
en mayúscula, { | } = T_A T_O T_U, ~ = T_ENIE, ! = T_EXCLAMACION, T_0..T_9 dígitos, . , - ? y espacio.

Uso:  py -3.11 tools/export_md_textos.py
"""
import os, re

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FUENTE = os.path.join(RAIZ, 'original', 'Source-English-Spanish', 'Source-English-Spanish', 'H DataSup.asm')
COMUN = os.path.join(os.path.dirname(FUENTE), 'H Data.asm')
SRC = os.path.join(RAIZ, 'md', 'src')
TEXTOS = {'Texto_Marcador': 'tx_creditos', 'Texto_NuevoMenu': 'tx_elige_zona', 'Texto_Intro0': 'tx_intro_fecha',
          'Texto_Intro01': 'tx_intro_templo', 'Texto_Intro1': 'tx_intro_telegrama1', 'Texto_Intro2': 'tx_intro_telegrama2',
          'Texto_End1': 'tx_end1', 'Texto_End2': 'tx_end2', 'Texto_End21': 'tx_end21',
          'Texto_End5': 'tx_end5', 'Texto_End6': 'tx_end6', 'Texto_End7': 'tx_end7', 'Texto_End8': 'tx_end8',
          'Texto_Outtro10': 'tx_outtro', 'Texto_Outtro2': 'tx_outtro2'}
# créditos de la intro, en el orden en que salen (H Intro.asm): tres líneas cada uno
CREDITOS = ['Texto_Intro%s' % n for n in ('3', '4', '5', '6', '7', '71', '72')]
SIMBOLOS = {'T_MA': 'A', 'T_ME': 'E', 'T_MP': 'P', 'T_MR': 'R', 'T_MS': 'S', 'T_A': '{', 'T_O': '|', 'T_U': '}',
            'T_ENIE': '~', 'T_PUNTO': '.', 'T_COMA': ',', 'T_GUION': '-', 'T_EXCLAMACION': '!', 'T_INTERROGACION': '?',
            'T_ESPACIO': ' '}
SIMBOLOS.update({'T_%d' % d: str(d) for d in range(10)})


# extra del port: va detrás de los créditos del original que se desplazan en el título, igual en los dos idiomas
CREDITO_PORT = ' - md version by kapitostes 2026'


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


def cadenas(lineas, etiqueta, n=1):
    """Las n cadenas codificadas que empiezan en una etiqueta: sus DM, cada una hasta su 255.

    Si hay más etiquetas a mitad de cadena (p. ej. Texto_Outtro10..15), se siguen leyendo hasta el 255:
    en el original son solo marcas de dirección dentro del mismo texto.
    """
    res, actual, dentro = [], '', False
    for l in lineas:
        l = l.split(';')[0]
        m = re.match(r'\s*(\w+)?\s*DM\s+(.*)$', l, re.I)
        if not m: continue
        if m.group(1):
            if not dentro:
                dentro = m.group(1) == etiqueta
            elif actual == '' and res:
                # Nueva etiqueta tras un 255: fin de los datos de esta etiqueta
                break
            # Si no: etiqueta intermedia a mitad de cadena (Outtro11..) — seguir
        if not dentro: continue
        for item in re.findall(r'"[^"]*"|[^,\s]+', m.group(2)):
            if item.startswith('"'): actual += item[1:-1].lower()
            elif item == '255':
                res.append(actual); actual = ''
                if len(res) == n: return res
            else: actual += SIMBOLOS[item]
    raise ValueError('sin 255: %s' % etiqueta)


def main():
    es, en = ramas()
    comun = open(COMUN, encoding='latin-1').read().splitlines()   # sin ramas: igual en los dos idiomas
    idiomas = (('es', es + comun), ('en', en + comun))
    with open(os.path.join(SRC, 'textos_data.h'), 'w', encoding='utf-8') as h:
        h.write('// Generado por tools/export_md_textos.py: no editar (textos del original, fuera de git)\n#pragma once\n')
        for nombre in TEXTOS.values():
            h.write('extern const char %s_es[];\nextern const char %s_en[];\n' % (nombre, nombre))
        for idioma, _ in idiomas:
            h.write('extern const char *const tx_intro_creditos_%s[%d][3];\n' % (idioma, len(CREDITOS)))
    with open(os.path.join(SRC, 'textos_data.c'), 'w', encoding='utf-8') as c:
        c.write('// Generado por tools/export_md_textos.py: no editar (textos del original, fuera de git)\n'
                '#include "textos_data.h"\n\n')
        for etiqueta, nombre in TEXTOS.items():
            for idioma, lineas in idiomas:
                t = cadenas(lineas, etiqueta)[0]
                if etiqueta == 'Texto_Marcador': t = t.rstrip() + CREDITO_PORT
                print('%s (%s): %s' % (etiqueta, idioma, t))
                c.write('const char %s_%s[] = "%s";\n' % (nombre, idioma, t))
        for idioma, lineas in idiomas:
            c.write('\nconst char *const tx_intro_creditos_%s[%d][3] = {\n' % (idioma, len(CREDITOS)))
            for etiqueta in CREDITOS:
                t = cadenas(lineas, etiqueta, 3)
                print('%s (%s): %r' % (etiqueta, idioma, t))
                c.write('    {%s},\n' % ', '.join('"%s"' % x for x in t))
            c.write('};\n')


if __name__ == '__main__':
    main()
