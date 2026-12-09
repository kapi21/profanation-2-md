"""Traza de los cambios de pantalla de Abu en el original (Update_Prota, una llamada).

Arranca la partida, fuerza la pantalla y, sin seguir el bucle del juego, llama a Update_Prota con Abu
colocado en el borde. Graba Pantalla_Siguiente y el SPRITE0 que deja esa llamada.

Un caso: dirección, X, Y, teclado, checks de entrada, camino (id y desplazamiento). Andar y caer cubren
los bordes; además, cada borde se cruza con CHECK_PATH al principio, en medio y al final del salto
(vertical, diagonal y corto). Si la salida es 255, el original no pone CHECK_CAMBIO.

Uso:  py -3.11 tools/trace_cambio.py n [n ...]
Salida: ref/out/trazas/cambio_sala<n>.txt (fuera de git)
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
OUT = os.path.join(RAIZ, 'ref', 'out', 'trazas')
JUGAR = '3600-3610:espacio,4000-4010:3'
RET = 0xFFF0
# mismo orden que prota_paths / el enum DSPR_* de prota.h
PATHS = ['PATH_SALTO_VERTICAL', 'PATH_SALTO_VERTICAL_IZQDA', 'PATH_SALTO_VERTICAL_DCHA',
         'PATH_SALTO_VERTICAL_CORTO', 'PATH_SALTO_VERTICAL_IZQDA_CORTO', 'PATH_SALTO_VERTICAL_DCHA_CORTO']
DSPR = ['DSPR_PROTA_REPOSO', 'DSPR_PROTA_ANDAR', 'DSPR_PROTA_CAYENDO', 'DSPR_PROTA_AGACHAR',
        'DSPR_PROTA_SALTAR', 'DSPR_PROTA_SALTAR_CORTO', 'DSPR_PROTA_SALTAR_VL', 'DSPR_PROTA_SALTAR_CVL']
IZQ, DER, ARR, ABA = 1 << 2, 1 << 3, 1 << 0, 1 << 1
CHECK_PATH = 1


def _bytes_caminos():
    """Los 6 caminos de prota_data.c, en el orden de PATHS. Cada paso: horizontal, vertical; 255 acaba."""
    import re
    texto = open(os.path.join(RAIZ, 'md', 'src', 'prota_data.c'), encoding='utf-8').read()
    out = []
    for nombre in PATHS:
        m = re.search(r'%s\[\] = \{([^}]+)\}' % nombre, texto)
        out.append([int(x) for x in m.group(1).split(',') if x.strip()])
    return out


PATH_BYTES = _bytes_caminos()


def pasos(path, quiere):
    """Desplazamientos (principio, medio y final) cuyo paso cumple quiere(horizontal, vertical)."""
    b = PATH_BYTES[path]
    hits = [i for i in range(0, len(b) - 1, 2) if b[i] != 255 and quiere(b[i], b[i + 1])]
    if not hits:
        return []
    elegidos = [hits[0], hits[len(hits) // 2], hits[-1]]
    return list(dict.fromkeys(elegidos))


def casos():
    """Andar y caer como la fase 1, más saltos con CHECK_PATH que cruzan cada borde
    al principio, en medio y al final del camino."""
    ys, xs = (16, 40, 64, 96), (0, 16, 32, 48)
    c = [('izq', 0, y, IZQ, 0, 255, 0) for y in ys]
    c += [('der', x, 40, DER, 0, 255, 0) for x in (60, 61)]
    c += [('der', 60, y, DER, 0, 255, 0) for y in ys if y != 40]
    c += [('aba', x, 112, 0, 0, 255, 0) for x in xs]
    c += [('aba', 8, 105, 0, 0, 255, 0)]          # y+gravedad+alto == 129: el borde justo
    c += [('arr', x, 0, 0, CHECK_PATH, 0, 0) for x in xs]
    # Salto diagonal: el paso horizontal cruza el borde (Haz_Camino, antes que la vertical).
    for pid, nombre in ((1, 'izq'), (4, 'izq')):
        for ofs in pasos(pid, lambda h, v: h >> 4):
            for y in (16, 64):
                c.append((nombre, 0, y, 0, CHECK_PATH, pid, ofs))
    for pid, nombre in ((2, 'der'), (5, 'der')):
        for ofs in pasos(pid, lambda h, v: h & 15):
            for y in (16, 64):
                c.append((nombre, 60, y, 0, CHECK_PATH, pid, ofs))
    # Caer durante el salto (vertical puro, y lateral lejos del borde para no salir de lado antes).
    for pid in (0, 3, 1, 2):
        for ofs in pasos(pid, lambda h, v: v & 15):
            for x in (16, 40):
                c.append(('aba', x, 112, 0, CHECK_PATH, pid, ofs))
    # Subir con salto lateral, en una X que el paso horizontal no se lleva del mapa.
    for pid in (1, 2, 4, 5):
        for ofs in pasos(pid, lambda h, v: v >> 4):
            for x in (16, 40):
                c.append(('arr', x, 0, 0, CHECK_PATH, pid, ofs))
    return c


def llama(cpc):
    """Ejecuta Update_Prota (IX=SPRITE0) y vuelve. No restaura la RAM: el resultado queda en SPRITE0."""
    m, mem, sym = cpc.m, cpc.m.memory, cpc.sym
    mem[sym['SEMAFORO_SPR_INT_PROTA']] = mem[sym['DIFICULTAD']]
    m.ix = sym['SPRITE0']
    m.sp = RET
    mem[RET] = RET & 255
    mem[RET + 1] = RET >> 8
    m.pc = sym['UPDATE_PROTA']
    m.ticks_to_stop = 100000
    m.set_breakpoint(RET)
    while m.pc != RET:
        m.run()
        if m.pc == RET:
            break
        m.step_over_breakpoint()
    m.clear_breakpoint(RET)


def prepara(cpc, caso):
    sym, mem = cpc.sym, cpc.m.memory
    _, x, y, tecla, checks, path, ofs = caso
    s0 = sym['SPRITE0']
    for i in range(22):
        mem[s0 + i] = 0
    mem[s0 + 1], mem[s0 + 2] = 4, 16          # ancho, alto (DE=#0410)
    mem[s0 + 3] = mem[s0 + 4] = x             # X, ANTX
    mem[s0 + 5] = mem[s0 + 6] = y             # Y, ANTY
    d = sym['DSPR_PROTA_REPOSO']              # el port no tiene puntero nulo: 0 es REPOSO
    mem[s0 + 7], mem[s0 + 8] = d & 255, d >> 8
    mem[s0 + 18] = checks
    mem[sym['PANTALLA_SIGUIENTE']] = 255
    if path != 255:
        a = sym[PATHS[path]] + ofs
        mem[s0 + 16], mem[s0 + 17] = a & 255, a >> 8
    mem[sym['TECLADO0']] = tecla


def resultado(cpc):
    sym, mem = cpc.sym, cpc.m.memory
    s0 = sym['SPRITE0']
    dspr = mem[s0 + 7] | mem[s0 + 8] << 8
    cual = 255
    for i, nombre in enumerate(DSPR):
        if sym.get(nombre) == dspr:
            cual = i
    return [mem[sym['PANTALLA_SIGUIENTE']], mem[s0 + 3], mem[s0 + 4], mem[s0 + 5], mem[s0 + 6],
            mem[s0 + 15], mem[s0 + 18], cual, mem[s0 + 9], mem[s0 + 10]]


def traza(n):
    cpc = CPC(SNA, parse_teclas(JUGAR))
    sym, mem = cpc.sym, cpc.m.memory
    res = {}

    def entra(c):
        if c.frame >= 4000 and 'forzada' not in res:
            res['forzada'] = True
            c.m.a = n
    cpc.parada('pinta_pantalla', entra)
    while 'forzada' not in res and cpc.frame < 4200:
        cpc.run_frame()
    assert 'forzada' in res
    cpc.quita_parada('pinta_pantalla')

    def sale(c):
        res['lista'] = True
    cpc.parada('salir_pp', sale)
    while 'lista' not in res and cpc.frame < 4600:
        cpc.run_frame()
    assert 'lista' in res
    cpc.quita_parada('salir_pp')

    nav = list(mem[sym['DATOS_PANTALLA_ACTUAL']:sym['DATOS_PANTALLA_ACTUAL'] + 4])
    assert mem[sym['PANTALLA_ACTUAL']] == n
    os.makedirs(OUT, exist_ok=True)
    ruta = os.path.join(OUT, 'cambio_sala%d.txt' % n)
    dirs = {'izq': 0, 'der': 1, 'arr': 2, 'aba': 3}
    with open(ruta, 'w') as f:
        f.write('# sala %d nav %d %d %d %d\n' % (n, nav[0], nav[1], nav[2], nav[3]))
        f.write('# dir x y teclado checks path ofs | sig x antx y anty mirada checks dspr spr spr_a\n')
        for caso in casos():
            prepara(cpc, caso)
            pas = mem[sym['PAS_INTERRUPCION']]   # Estado_Reposo avanza el sprite segun su paridad
            llama(cpc)
            assert mem[sym['PANTALLA_ACTUAL']] == n, 'la llamada cambió de pantalla'
            nums = [dirs[caso[0]], caso[1], caso[2], caso[3], caso[4], caso[5], caso[6]] + resultado(cpc) + [pas]
            f.write(' '.join(map(str, nums)) + '\n')
    print('escrito', os.path.relpath(ruta, RAIZ), 'nav', nav, 'casos', len(casos()))


def main():
    for n in sys.argv[1:]:
        traza(int(n))


if __name__ == '__main__':
    main()
