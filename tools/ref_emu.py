"""Ejecuta el snapshot de referencia (ref/out/profa2_<idioma>.sna, v2 de rasm) en un Z80 emulado y pinta la pantalla.

Modelo de CPC mínimo (a partir de OPA_SMS/tools/cpc_intro_emu.py): gate array (tintas, modo), CRTC, PPI/PSG (teclado y
registros del AY), VSYNC e interrupción cada 52 líneas (6 por imagen de 312 líneas).

El juego parte la pantalla reprogramando el CRTC con esperas contadas al ciclo; el módulo z80 cuenta T-states reales sin
las esperas de memoria del CPC, así que no se intenta reproducir ese truco línea a línea. La imagen se compone a partir del
estado que deja cada interrupción (cadena myInt0..myInt5, Sig_Interrupcion = la siguiente):
- zona de juego (#C000, R9=7, 16 filas de 8 líneas): CRTC, tintas y modo justo antes de myInt3 (los pone myInt0/myInt1);
- marcador (#4000, R9=1, 32 filas de 2 líneas): justo antes de myInt5 (los pone myInt4).
En pantalla el juego va arriba y el marcador debajo (el VSYNC, R7=48, cae dentro del cuadro del marcador).

Uso:  py -3.11 tools/ref_emu.py [sna] [segundos] [salida.png] [teclas]
  teclas: lista "f0[-f1]:tecla" separada por comas, con f0-f1 en fotogramas (50 por segundo) y tecla un nombre de
  TECLAS o "fila.bit" de la matriz del CPC. Ej.: "1000-1010:3" pulsa el 3 del fotograma 1000 al 1010.
  En el menú: 3 = jugar, 2 = música sí/no. En partida: cursores o joystick, COPY o fuego.
"""
import os, sys
import numpy as np
from PIL import Image
from z80 import Z80Machine

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cpc import HW, LUT                 # tintas hardware y tabla de bits del modo 0

TICKS_LINE = 256                        # 64 us a 4 MHz

# matriz del teclado del CPC: nombre -> (fila, bit)
TECLAS = {
    'arriba': (0, 0), 'derecha': (0, 1), 'abajo': (0, 2), 'izquierda': (1, 0), 'copy': (1, 1),
    'enter': (2, 2), 'intro': (0, 6), 'shift': (2, 5), 'control': (2, 7), 'espacio': (5, 7), 'esc': (8, 2),
    '1': (8, 0), '2': (8, 1), '3': (7, 1), '4': (7, 0), '5': (6, 1), '6': (6, 0), '7': (5, 1), '8': (5, 0),
    '9': (4, 1), '0': (4, 0),
    'q': (8, 3), 'w': (7, 3), 'e': (7, 2), 'r': (6, 2), 't': (6, 3), 'y': (5, 3), 'u': (5, 2), 'i': (4, 3),
    'o': (4, 2), 'p': (3, 3), 'a': (8, 5), 's': (7, 4), 'd': (7, 5), 'f': (6, 5), 'g': (6, 4), 'h': (5, 4),
    'j': (5, 5), 'k': (4, 5), 'l': (4, 4), 'z': (8, 7), 'x': (7, 7), 'c': (7, 6), 'v': (6, 7), 'b': (6, 6),
    'n': (5, 6), 'm': (4, 6),
    'joy_arriba': (9, 0), 'joy_abajo': (9, 1), 'joy_izquierda': (9, 2), 'joy_derecha': (9, 3),
    'joy_fuego1': (9, 4), 'joy_fuego2': (9, 5),
}


def parse_teclas(texto):
    out = []
    for k in [x for x in (texto or '').split(',') if x]:
        f, t = k.split(':')
        f0, f1 = (f.split('-') + [f])[:2]
        fila, bit = TECLAS[t] if t in TECLAS else map(int, t.split('.'))
        out.append((int(f0), int(f1), fila, bit))
    return out


class CPC:
    def __init__(self, sna_path, keys=(), sym_path=None):
        d = open(sna_path, 'rb').read()
        assert d[:8] == b'MV - SNA', 'no es un snapshot'
        self.m = m = Z80Machine()
        m.set_memory_block(0, d[0x100:0x100 + 0x10000])
        r = lambda o: d[o] | d[o + 1] << 8
        m.af, m.bc, m.de, m.hl = r(0x11), r(0x13), r(0x15), r(0x17)
        m.ix, m.iy, m.sp, m.pc = r(0x1D), r(0x1F), r(0x21), r(0x23)
        m.iff1 = d[0x1B]; m.iff2 = d[0x1C]
        self.ink = [0x40 | (v & 31) for v in d[0x2F:0x2F + 17]]
        self.mode = d[0x40] & 3
        self.crtc = list(d[0x43:0x43 + 18])
        self.pen = 0; self.crtc_sel = 0; self.ppi_a = 0; self.psg_sel = 0; self.psg_mode = 0; self.kbrow = 0
        self.ay = [0] * 16; self.vsync = False; self.frame = 0
        self.keys = list(keys)                   # [(f0, f1, fila, bit)]
        self.sym = simbolos(sym_path or os.path.splitext(sna_path)[0] + '.sym')
        self.zona = {}                           # 'juego'/'marcador' -> (crtc, tintas, modo)
        self.paradas = {}                        # dirección -> función(cpc) al pasar el PC por ella
        m.set_output_callback(self.outp); m.set_input_callback(self.inp)

    def outp(self, port, v):
        hi = port >> 8
        if (hi & 0xC0) == 0x40:
            f = v >> 6
            if f == 0: self.pen = 16 if v & 0x10 else v & 15
            elif f == 1: self.ink[self.pen] = 0x40 | (v & 31)
            elif f == 2: self.mode = v & 3
        elif (hi & 0x43) == 0x00: self.crtc_sel = v & 31
        elif (hi & 0x43) == 0x01:
            if self.crtc_sel < 18: self.crtc[self.crtc_sel] = v
        elif (hi & 0x0B) == 0x00:
            self.ppi_a = v
            if self.psg_mode == 3: self.psg_sel = v & 15
            elif self.psg_mode == 2: self.ay[self.psg_sel] = v
        elif (hi & 0x0B) == 0x02:
            self.kbrow = v & 15; self.psg_mode = v >> 6
            if self.psg_mode == 3: self.psg_sel = self.ppi_a & 15
            elif self.psg_mode == 2: self.ay[self.psg_sel] = self.ppi_a

    def inp(self, port):
        hi = port >> 8
        if (hi & 0x0B) == 0x00:                  # PSG reg 14 = fila del teclado
            v = 0xFF
            for f0, f1, fila, bit in self.keys:
                if f0 <= self.frame <= f1 and fila == self.kbrow: v &= ~(1 << bit)
            return v
        if (hi & 0x0B) == 0x01: return 0x1E | (1 if self.vsync else 0)
        return 0xFF

    def parada(self, donde, fn):
        """Llama a fn(cpc) cada vez que el PC pasa por donde (dirección o símbolo)."""
        a = self.sym[donde.upper()] if isinstance(donde, str) else donde
        self.paradas[a] = fn
        self.m.set_breakpoint(a)

    def quita_parada(self, donde):
        a = self.sym[donde.upper()] if isinstance(donde, str) else donde
        self.paradas.pop(a, None)
        self.m.clear_breakpoint(a)

    def _corre(self):
        m = self.m
        while True:
            rv = m.run()
            if rv & m._BREAKPOINT_HIT:
                fn = self.paradas.get(m.pc)
                if fn: fn(self)
                m.step_over_breakpoint()
                if m.ticks_to_stop > 0: continue
            break

    def peek(self, nombre):
        return self.m.memory[self.sym[nombre.upper()]]

    def run_frame(self):
        """Un fotograma: VSYNC en las líneas 0-7, interrupciones en 2, 54, ... 262."""
        m = self.m
        ev = sorted([(0, 'vs1'), (8, 'vs0')] + [(2 + 52 * k, 'int') for k in range(6)])
        line = 0
        for (l, e) in ev + [(312, 'fin')]:
            if l > line:
                m.ticks_to_stop = TICKS_LINE * (l - line)
                self._corre()
                line = l
            if e == 'vs1': self.vsync = True
            elif e == 'vs0': self.vsync = False
            elif e == 'int':
                sig = self.peek('Sig_Interrupcion')
                estado = (list(self.crtc), list(self.ink), self.mode)
                if sig == 3: self.zona['juego'] = estado
                elif sig == 5: self.zona['marcador'] = estado
                if m.iff1: m.on_handle_active_int()
        self.frame += 1


def simbolos(path):
    d = {}
    if os.path.isfile(path):
        for l in open(path, encoding='latin-1'):
            p = l.split()
            if len(p) >= 2: d[p[0].upper()] = int(p[1].lstrip('#'), 16)
    return d


def pinta_zona(mem, crtc, ink, mode):
    """Pinta una zona con sus registros del CRTC (R1 ancho, R6 filas, R9 líneas por fila, R12/R13 inicio). Modo 0."""
    r1, r6, r9 = crtc[1] or 32, crtc[6] or 16, (crtc[9] & 31) + 1
    ma = crtc[12] << 8 | crtc[13]
    pal = np.array([HW[0x40 | (ink[i] & 31)] for i in range(16)], np.uint8)
    img = np.zeros((r6 * r9, r1 * 8), np.uint8)          # modo 0: pixel doble de ancho
    for fila in range(r6):
        for ra in range(r9):
            base = ((ma & 0x3000) << 2) | ((ra & 7) << 11)
            fila_ma = ma + fila * r1
            datos = np.array([mem[base | ((((fila_ma + x) & 0x3FF) << 1) + k)] for x in range(r1) for k in (0, 1)], np.uint8)
            img[fila * r9 + ra] = np.repeat(LUT[datos].reshape(-1), 2)
    return pal[img]


def pinta(cpc):
    """Imagen completa: juego arriba, marcador debajo, con un borde de 8 líneas del color del borde."""
    mem = cpc.m.memory
    partes = [pinta_zona(mem, *cpc.zona[z]) for z in ('juego', 'marcador') if z in cpc.zona]
    if not partes: return np.zeros((8, 8, 3), np.uint8)
    w = max(p.shape[1] for p in partes)
    borde = HW[0x40 | (cpc.ink[16] & 31)]
    out = [np.full((8, w + 16, 3), borde, np.uint8)]
    for p in partes:
        f = np.full((p.shape[0], w + 16, 3), borde, np.uint8); f[:, 8:8 + p.shape[1]] = p
        out.append(f)
    out.append(np.full((8, w + 16, 3), borde, np.uint8))
    return np.concatenate(out)


def guarda(img, path, escala=2):
    Image.fromarray(img).resize((img.shape[1] * escala, img.shape[0] * escala), Image.NEAREST).save(path)


def main():
    sna = sys.argv[1] if len(sys.argv) > 1 else os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
    secs = float(sys.argv[2]) if len(sys.argv) > 2 else 5
    out = sys.argv[3] if len(sys.argv) > 3 else os.path.join(RAIZ, 'ref', 'out', 'emu.png')
    cpc = CPC(sna, parse_teclas(sys.argv[4] if len(sys.argv) > 4 else ''))
    for _ in range(int(secs * 50)):
        cpc.run_frame()
    print('PC=%04X tras %d fotogramas' % (cpc.m.pc, cpc.frame))
    for z, (c, ink, mode) in cpc.zona.items():
        print('%s: R1=%d R6=%d R9=%d R12=%02X R13=%02X modo=%d' % (z, c[1], c[6], c[9], c[12], c[13], mode))
    guarda(pinta(cpc), out)
    print('guardado', out)


if __name__ == '__main__':
    main()
