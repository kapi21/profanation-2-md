"""Genera el zip del código fuente para itch.io y la release de GitHub (GPL v3).

Mete lo que está en git (más lo nuevo sin ignorar), los datos generados (md/src/*_data.c/.h y md/src/boot/,
para compilar sin regenerar nada) y el código y los discos del original de 4MHz (GPL), como el zip de OPA.
No mete itchio/ (arte y textos de la página), ni lo que está en .gitignore salvo lo de arriba.

Uso: python tools/make_source_zip.py [salida]   (por defecto release/profanation-2-md-source.zip)
"""
import glob, os, subprocess, sys, zipfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PREFIJO = 'profanation-2-md-source/'
EXTRA = ['md/src/*_data.c', 'md/src/*_data.h', 'md/src/boot/*',
         'original/Source-English-Spanish.zip', 'games/Profanation-2-EnglishDSK.zip', 'games/Profanation-2-EspañolDSK.zip']
FUERA = ('itchio/',)


def main():
    salida = sys.argv[1] if len(sys.argv) > 1 else os.path.join(RAIZ, 'release', 'profanation-2-md-source.zip')
    git = subprocess.run(['git', 'ls-files', '-z', '--cached', '--others', '--exclude-standard'],
                         cwd=RAIZ, capture_output=True, check=True).stdout.decode('utf-8').split('\0')
    rutas = {r for r in git if r and os.path.isfile(os.path.join(RAIZ, r)) and not r.startswith(FUERA)}
    for patron in EXTRA:
        hallados = glob.glob(os.path.join(RAIZ, patron))
        if not hallados:
            sys.exit('falta ' + patron)
        rutas |= {os.path.relpath(h, RAIZ).replace(os.sep, '/') for h in hallados}
    os.makedirs(os.path.dirname(salida), exist_ok=True)
    with zipfile.ZipFile(salida, 'w', zipfile.ZIP_DEFLATED) as z:
        for r in sorted(rutas):
            z.write(os.path.join(RAIZ, r), PREFIJO + r)
    print('escrito %s (%d archivos, %d KB)' % (salida, len(rutas), os.path.getsize(salida) // 1024))


if __name__ == '__main__':
    main()
