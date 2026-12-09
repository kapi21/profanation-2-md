"""Traza de choque Abu-enemigos en el original (rectangles_collide, llamado desde myInt2).

Abu queda parado (sin BIT_UPD), así los enemigos siguen el mismo ciclo que trace_malos.py. Al final de cada
fotograma se llama a la rutina del original con varias cajas de Abu y se anota, por posición:
  bit 7 = muerte (carry: el primer enemigo activo con CHECK_MATA que solapa)
  bits 0-5 = SPRITE1-6 a los que el original puso CHECK_ACTIVAR (piedra; se restaura después, no cae)

La caja de Abu no cambia en toda la partida: Inicializa_Sprite la fija con DE=#0410
(H Ppal.asm) y Rst_Sprite0 solo la copia desde SPRITEB. Salto, agachado y caída cambian el dibujo, no _ANCHO/_ALTO.

Uso:  py -3.11 tools/trace_choque.py n [n ...] [-f fotogramas]
Salida: ref/out/trazas/choque_sala<n>.txt (fuera de git).
Cabecera: caja de Abu y la rejilla (carga). Cada fotograma: estado de SPRITE1-6, máscaras de la rejilla,
y los bordes de ese fotograma que la rejilla no trae (nextra, y x y máscara por cada uno).
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
OUT = os.path.join(RAIZ, 'ref', 'out', 'trazas')
JUGAR = '3600-3610:espacio,4000-4010:3'
ANCHO, ALTO, X, Y, CHECKS = 1, 2, 3, 5, 18
BIT_UPD = 0x08
CHECK_ACTIVAR = 5
RET = 0xFFF0          # dirección de retorno de la llamada artificial (no la ejecuta el juego)


def posiciones(mem, sym):
    """Rejilla cada 8 y los bordes de solape de cada enemigo en la carga, más el desborde de 8 bits."""
    pos = []
    for y in range(0, 128, 16):
        for x in range(0, 32, 8):
            pos.append((x, y))
    base = sym['SPRITE1']
    for i in range(6):
        b = base + 22 * i
        x, y, an, al = mem[b + X], mem[b + Y], mem[b + ANCHO], mem[b + ALTO]
        if an == 0 or al == 0:
            continue
        for dx, dy in ((0, 0), (-1, 0), (0, -1), (an, 0), (0, al), (an - 1, 0), (0, al - 1)):
            pos.append(((x + dx) & 255, (y + dy) & 255))
    pos += [(255, 40), (250, 40), (20, 255), (20, 240)]
    visto, unicas = set(), []
    for p in pos:
        if p not in visto:
            visto.add(p)
            unicas.append(p)
    return unicas


def bordes_ciclo(mem, sym, fijas):
    """Bordes de solape de cada enemigo activo AHORA que no están ya en la rejilla de la carga."""
    base = sym['SPRITE1']
    visto = set(fijas)
    out = []
    for i in range(6):
        if not (mem[sym['SPRITE%d_INT' % (i + 1)]] & BIT_UPD):
            continue
        b = base + 22 * i
        x, y, an, al = mem[b + X], mem[b + Y], mem[b + ANCHO], mem[b + ALTO]
        if an == 0 or al == 0:
            continue
        for dx, dy in ((0, 0), (-1, 0), (0, -1), (an, 0), (0, al), (an - 1, 0), (0, al - 1)):
            p = ((x + dx) & 255, (y + dy) & 255)
            if p not in visto:
                visto.add(p)
                out.append(p)
    return out


def llama(cpc, iy):
    """Ejecuta rectangles_collide (IX=SPRITE0, IY=enemigo) y devuelve si el carry quedó puesto."""
    m = cpc.m
    mem = m.memory
    # La llamada no puede dejar rastro: R entra en el azar y el prefijo IX/IY se queda activo.
    vista = m.get_state_view()
    cpu = bytes(vista)
    m.ix = cpc.sym['SPRITE0']
    m.iy = iy
    m.sp = RET
    mem[RET] = RET & 255
    mem[RET + 1] = RET >> 8
    m.pc = cpc.sym['RECTANGLES_COLLIDE']
    m.ticks_to_stop = 20000
    m.set_breakpoint(RET)
    while m.pc != RET:
        m.run()
        if m.pc == RET:
            break
        m.step_over_breakpoint()
    # El estado del Z80 incluye los 64 KB: al restaurarlo se desharía el SET CHECK_ACTIVAR.
    carry = m.f & 1
    checks = mem[iy + CHECKS]
    vista[:] = cpu
    m.clear_breakpoint(RET)
    mem[iy + CHECKS] = checks
    return carry


def sonda(cpc, abu):
    """Una pasada de myInt2 en Python sobre el estado actual: máscara muerte|activar. Restaura los CHECKS."""
    sym, mem = cpc.sym, cpc.m.memory
    s0 = sym['SPRITE0']
    mem[s0 + X], mem[s0 + Y] = abu
    base = sym['SPRITE1']
    checks = [mem[base + 22 * i + CHECKS] for i in range(6)]
    muerte, activar = 0, 0
    for i in range(6):
        if not (mem[sym['SPRITE%d_INT' % (i + 1)]] & BIT_UPD):
            continue
        b = base + 22 * i
        if llama(cpc, b):
            muerte = 0x80
            break
        if mem[b + CHECKS] & (1 << CHECK_ACTIVAR) and not (checks[i] & (1 << CHECK_ACTIVAR)):
            activar |= 1 << i
        mem[b + CHECKS] = checks[i]
    for i in range(6):
        mem[base + 22 * i + CHECKS] = checks[i]
    return muerte | activar


def traza(n, fotogramas):
    cpc = CPC(SNA, parse_teclas(JUGAR))
    sym, mem = cpc.sym, cpc.m.memory
    res = {}

    def entra(c):
        if c.frame >= 4000 and 'forzada' not in res:
            res['forzada'] = c.frame
            c.m.a = n
    cpc.parada('pinta_pantalla', entra)
    while 'forzada' not in res and cpc.frame < 4200:
        cpc.run_frame()
    assert 'forzada' in res, 'no se llegó a Pinta_Pantalla'
    cpc.quita_parada('pinta_pantalla')

    def sale(c):
        if 'ini' not in res:
            mem[sym['SPRITE0_INT']] &= ~BIT_UPD & 0xFF
            res['ini'] = True
    cpc.parada('salir_pp', sale)
    while 'ini' not in res and cpc.frame < 4600:
        cpc.run_frame()
    assert 'ini' in res, 'no se llegó a salir_pp'
    cpc.quita_parada('salir_pp')

    s0 = sym['SPRITE0']
    aw, ah = mem[s0 + ANCHO], mem[s0 + ALTO]
    parque = (mem[s0 + X], mem[s0 + Y])   # la sonda lo mueve; si se queda en una salida, la sala cambia
    pos = posiciones(mem, sym)
    os.makedirs(OUT, exist_ok=True)
    ruta = os.path.join(OUT, 'choque_sala%d.txt' % n)
    with open(ruta, 'w') as f:
        f.write('# sala %d abu %d %d posiciones %d\n' % (n, aw, ah, len(pos)))
        f.write('# ' + ' '.join('%d,%d' % p for p in pos) + '\n')
        for k in range(fotogramas):
            mem[sym['SPRITE0_INT']] &= ~BIT_UPD & 0xFF
            mem[s0 + X], mem[s0 + Y] = parque
            cpc.run_frame()
            assert mem[sym['PANTALLA_ACTUAL']] == n, 'cambió de pantalla en el fotograma %d' % k
            base = sym['SPRITE1']
            grupos = []
            for i in range(6):
                b = base + 22 * i
                activo = 1 if mem[sym['SPRITE%d_INT' % (i + 1)]] & BIT_UPD else 0
                grupos += [activo, mem[b + X], mem[b + Y], mem[b + ANCHO], mem[b + ALTO], mem[b + CHECKS]]
            masks = [sonda(cpc, p) for p in pos]
            extra = bordes_ciclo(mem, sym, pos)
            emasks = [sonda(cpc, p) for p in extra]
            cola = [len(extra)]
            for p, msk in zip(extra, emasks):
                cola += [p[0], p[1], msk]
            mem[s0 + X], mem[s0 + Y] = parque
            f.write(' '.join(map(str, [k, mem[sym['PAS_INTERRUPCION']]] + grupos + masks + cola)) + '\n')
    print('escrito', os.path.relpath(ruta, RAIZ), 'abu', aw, ah, 'posiciones', len(pos))


def main():
    args = sys.argv[1:]
    fot = 600
    if '-f' in args:
        i = args.index('-f')
        fot = int(args[i + 1])
        del args[i:i + 2]
    for n in args:
        traza(int(n), fot)


if __name__ == '__main__':
    main()
