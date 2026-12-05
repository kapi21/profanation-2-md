"""Compila el original de CPC con rasm para tener una referencia (snapshot .sna) sin tocar original/.

Copia el fuente a ref/out/src_<idioma>/, adapta las directivas de WinAPE que rasm no entiende
(READ -> INCLUDE, WRITE DIRECT fuera) y, si se pide, pone Espanol equ 1. Luego llama a rasm.

Uso:  py -3.11 tools/build_ref.py [en|es|todos]
Salida: ref/out/profa2_<idioma>.sna (+ .sym con símbolos en formato WinAPE)
"""
import os, re, shutil, subprocess, sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(RAIZ, 'original', 'Source-English-Spanish', 'Source-English-Spanish')
OUT = os.path.join(RAIZ, 'ref', 'out')
RASM = os.path.join(RAIZ, 'herramientas', 'bin', 'rasm_w64.exe')


# Las macros de "H macros.asm" en sintaxis de rasm (parámetros entre llaves, etiquetas locales con @).
# Mismo código generado que en WinAPE. WAIT_CYCLES: WinAPE calcula de izquierda a derecha.
MACROS_RASM = r'''; MACROS (adaptadas a rasm por tools/build_ref.py)

MACRO	SET_CRTC_REG, _reg, _value
	LD	BC,#BC00+{_reg}
	OUT	(C),C
	LD	BC,#BD00+{_value}
	OUT	(C),C
MEND

MACRO	BORDER_COLOR, _value
	LD	BC,#7F10
	OUT	(C),C
	LD	C,{_value}
	OUT	(C),C
MEND

MACRO	WAIT_CYCLES, _cycles
	LD	B,({_cycles}-1)/4
@change_waitLoop
	DJNZ	@change_waitLoop
	defs	({_cycles})-(((({_cycles})-1)/4)*4)-1,0
MEND

MACRO rota_a_de_de
	LD	A,(DE)
	AND	%01010101
	RLCA
	LD 	C,A
	LD	A,(DE)
	AND	%10101010
	RRCA
	OR	C
MEND
'''


def hex_amp(l):
    """&39 (hexadecimal de WinAPE) -> #39, fuera de comentarios y cadenas."""
    out, cad = [], None
    i = 0
    while i < len(l):
        c = l[i]
        if cad:
            out.append(c)
            if c == cad:
                cad = None
        elif c in '"\'':
            cad = c; out.append(c)
        elif c == ';':
            out.append(l[i:]); break
        elif c == '&' and i + 1 < len(l) and l[i + 1] in '0123456789abcdefABCDEF':
            out.append('#')
        else:
            out.append(c)
        i += 1
    return ''.join(out)


def adapta(texto, espanol):
    lineas = []
    for l in texto.split('\n'):
        l = hex_amp(l)
        s = l.strip()
        if re.match(r'(?i)^write\s+direct\b', s):
            l = ';' + l                              # WinAPE: escribe en su memoria; rasm hace el snapshot
        l = re.sub(r'(?i)^(\s*)read(\s+")', r'\1INCLUDE\2', l)
        l = re.sub(r'^\.([A-Za-z_]\w*)', r'\1', l)    # .etiqueta (Maxam) -> etiqueta
        if espanol is not None:
            l = re.sub(r'(?i)^(\s*Espanol\s+equ\s+)\d+', lambda m: m.group(1) + ('1' if espanol else '0'), l)
        lineas.append(l)
    return '\n'.join(lineas)


def prepara(idioma):
    dst = os.path.join(OUT, 'src_' + idioma)
    if os.path.isdir(dst):
        shutil.rmtree(dst)
    shutil.copytree(SRC, dst)
    for nombre in os.listdir(dst):
        if nombre.lower().endswith('.asm'):
            ruta = os.path.join(dst, nombre)
            with open(ruta, 'rb') as f:
                t = f.read().decode('latin-1')
            t = MACROS_RASM if nombre.lower() == 'h macros.asm' else adapta(t, idioma == 'es')
            if nombre.lower() == 'h ppal.asm':
                t = 'BUILDSNA\nBANKSET 0\n' + t      # snapshot de 64 KB; "run start" pone el PC
            with open(ruta, 'wb') as f:
                f.write(t.encode('latin-1'))
    return dst


def compila(idioma):
    dst = prepara(idioma)
    sna = os.path.join(OUT, 'profa2_%s.sna' % idioma)
    sym = os.path.join(OUT, 'profa2_%s.sym' % idioma)
    r = subprocess.run([RASM, 'H Ppal.asm', '-m', '-oi', sna, '-v2', '-os', sym, '-sw'],
                       cwd=dst, capture_output=True)
    salida = (r.stdout + r.stderr).decode('latin-1')
    print(salida.strip()[-3000:])
    ok = r.returncode == 0 and os.path.isfile(sna)
    print('%s: %s' % (idioma, ('OK ' + sna) if ok else 'FALLO'))
    return ok


if __name__ == '__main__':
    arg = sys.argv[1] if len(sys.argv) > 1 else 'en'
    idiomas = ['en', 'es'] if arg == 'todos' else [arg]
    os.makedirs(OUT, exist_ok=True)
    sys.exit(0 if all(compila(i) for i in idiomas) else 1)
