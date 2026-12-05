"""Trazas de referencia del prota (Update_Prota) grabadas en el original, en el Z80 emulado.

Por cada llamada a Update_Prota que actualiza de verdad (SEMAFORO_SPR_INT_PROTA == DIFICULTAD al entrar) se guarda el
estado de entrada y el de salida (parada temporal en la dirección de retorno). Así el port (md/src/prota.c) se prueba
transición a transición, sin depender del ritmo del emulador (que no va al ciclo).

Estado: los 22 bytes de SPRITE0 (_ID .. _CAD; los punteros _DSPR y _PATH se guardan además como etiqueta + desplazamiento)
y las variables globales que lee o escribe: TECLADO0, Pas_Interrupcion, PANTALLA_ACTUAL, DATOS_PANTALLA_ACTUAL (nav),
Pantalla_Siguiente, CHECK_OBJETO. Las durezas (MAPA_DUREZAS, 128 bytes) se guardan aparte, una vez por versión distinta.

Uso:  py -3.11 tools/trace_prota.py [secuencia ...]       (sin argumentos: todas las de SECUENCIAS)
Salida: ref/out/trazas/<secuencia>.json (fuera de git).
"""
import os, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ref_emu import CPC, RAIZ, parse_teclas

SNA = os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
OUT = os.path.join(RAIZ, 'ref', 'out', 'trazas')
JUGAR = '3600-3610:espacio,4000-4010:3'
T0 = 4100                       # primer fotograma de las secuencias (la pantalla 1 se pinta en el 4019)
CAMPOS = ['ID', 'ANCHO', 'ALTO', 'X', 'ANTX', 'Y', 'ANTY', 'DSPR_L', 'DSPR_H', 'SPR', 'SPR_A', 'BUFF_L', 'BUFF_H',
          'UPD_L', 'UPD_H', 'MIRADA', 'PATH_L', 'PATH_H', 'CHECKS', 'VIDAS', 'ICAD', 'CAD']

# nombre -> (teclas relativas a T0 "f0-f1:tecla,...", fotogramas a grabar). Pantalla 1: Abu empieza en X=8, Y=40;
# andando a la derecha cae del borde en X=14 y muere de la caída (Y=96): las trazas recogen también muerte y reaparición.
SECUENCIAS = {
    'reposo': ('', 300),
    'andar_derecha': ('0-250:derecha', 400),
    'andar_izquierda': ('0-10:derecha,30-200:izquierda', 300),
    'contra_muro': ('0-100:izquierda', 160),         # a la izquierda de X=8 hay pared: se gira y no avanza
    'salto_largo': ('0-2:arriba', 150),
    'salto_corto': ('0-2:abajo', 120),
    'salto_largo_derecha': ('0-2:arriba,0-60:derecha', 200),
    'salto_corto_derecha': ('0-2:abajo,0-60:derecha', 200),
    'salto_largo_izquierda': ('0-10:derecha,30-32:arriba,30-90:izquierda', 200),
    'salto_corto_izquierda': ('0-10:derecha,30-32:abajo,30-90:izquierda', 200),
    'arriba_mantenido': ('0-200:arriba', 260),
    'abajo_mantenido': ('0-200:abajo', 260),
    'paseo': ('0-60:derecha,40-42:arriba,90-150:derecha,120-122:abajo,170-260:izquierda,200-202:arriba,'
              '280-400:derecha,300-302:arriba,330-332:abajo', 500),
}


def desplaza(teclas, t0):
    out = []
    for k in [x for x in teclas.split(',') if x]:
        f, t = k.split(':')
        a, b = (f.split('-') + [f])[:2]
        out.append('%d-%d:%s' % (int(a) + t0, int(b) + t0, t))
    return ','.join(out)


def etiquetas(sym, prefijos):
    return sorted((a, n) for n, a in sym.items() if any(n.startswith(p) for p in prefijos))


def nombre_puntero(tabla, a):
    mejor = None
    for base, n in tabla:
        if base <= a: mejor = (n, a - base)
    return list(mejor) if mejor else [None, a]


def graba(nombre, teclas, n):
    cpc = CPC(SNA, parse_teclas(JUGAR + ',' + desplaza(teclas, T0)) if teclas else parse_teclas(JUGAR))
    sym, mem = cpc.sym, cpc.m.memory
    t_dspr = etiquetas(sym, ['DSPR_PROTA_'])
    t_path = etiquetas(sym, ['PATH_SALTO_'])
    s0 = sym['SPRITE0']
    pasos, durezas = [], []
    pend = {}

    def globales():
        a = sym['DATOS_PANTALLA_ACTUAL']
        return {'teclado0': mem[sym['TECLADO0']], 'pas_int': mem[sym['PAS_INTERRUPCION']],
                'pantalla': mem[sym['PANTALLA_ACTUAL']], 'nav': list(mem[a:a + 4]),
                'pantalla_sig': mem[sym['PANTALLA_SIGUIENTE']], 'check_objeto': mem[sym['CHECK_OBJETO']]}

    def estado():
        b = list(mem[s0:s0 + 22])
        e = dict(zip(CAMPOS, b))
        e['dspr'] = nombre_puntero(t_dspr, b[7] | b[8] << 8)
        e['path'] = nombre_puntero(t_path, b[16] | b[17] << 8)
        return e

    def id_durezas():
        d = list(mem[sym['MAPA_DUREZAS']:sym['MAPA_DUREZAS'] + 128])
        if d not in durezas: durezas.append(d)
        return durezas.index(d)

    def entra(c):
        if c.frame < T0 or 'ret' in pend: return
        if mem[sym['SEMAFORO_SPR_INT_PROTA']] != mem[sym['DIFICULTAD']]: return
        if c.m.ix != s0: return
        sp = c.m.sp
        ret = mem[sp] | mem[sp + 1] << 8
        pend.update(ret=ret, sp=sp + 2, antes=estado(), g_antes=globales(), dur=id_durezas(), frame=c.frame)
        c.parada(ret, sale)

    def sale(c):
        if 'ret' not in pend or c.m.sp != pend['sp']: return
        c.quita_parada(pend['ret'])
        pasos.append({'frame': pend['frame'] - T0, 'durezas': pend['dur'], 'antes': pend['antes'],
                      'g_antes': pend['g_antes'], 'despues': estado(), 'g_despues': globales()})
        pend.clear()

    cpc.parada('update_prota', entra)
    for _ in range(T0 + n):
        cpc.run_frame()
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, nombre + '.json'), 'w', encoding='utf-8') as f:
        json.dump({'secuencia': nombre, 'teclas': teclas, 'campos': CAMPOS, 'durezas': durezas, 'pasos': pasos}, f)
    xs = [(p['despues']['X'], p['despues']['Y']) for p in pasos]
    print('%-22s %3d pasos, %d durezas; X,Y: %s ... %s' % (nombre, len(pasos), len(durezas), xs[:3], xs[-2:]))


def main():
    nombres = sys.argv[1:] or list(SECUENCIAS)
    for nm in nombres:
        teclas, n = SECUENCIAS[nm]
        graba(nm, teclas, n)


if __name__ == '__main__':
    main()
