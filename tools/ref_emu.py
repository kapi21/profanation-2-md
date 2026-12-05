"""Ejecuta el snapshot de referencia (ref/out/profa2_<idioma>.sna, v2 de rasm) en un Z80 emulado y pinta la pantalla.

Modelo de CPC mínimo, sacado de OPA_SMS/tools/cpc_intro_emu.py: gate array (tintas, modo), CRTC, PPI/PSG (teclado y AY),
interrupción cada 52 líneas y VSYNC. El juego parte la pantalla con el CRTC (marcador en #4000, juego en #C000): por cada
interrupción se guardan los registros del CRTC y las tintas, y la imagen se compone con esas franjas.

Uso:  py -3.11 tools/ref_emu.py [sna] [segundos] [salida.png] [teclas]
  teclas: lista "fotograma:fila:bit[-fotograma_fin]" separada por comas (matriz del teclado del CPC), p. ej. "100:8:1-110"
"""
import os, sys
import numpy as np
from PIL import Image
from z80 import Z80Machine

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cpc import HW, LUT                 # tintas hardware y tabla de bits del modo 0

TICKS_LINE = 256                        # 64 us a 4 MHz
LINES = 312


class CPC:
    def __init__(self, sna_path, keys=()):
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
        self.keys = keys                         # [(f0, f1, fila, bit)]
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

    def run_frame(self):
        """Un fotograma: VSYNC en la línea 0-7, interrupciones en 2, 54, ... 262. Devuelve las franjas (crtc, tintas, modo)."""
        m = self.m
        ev = sorted([(0, 'vs1'), (8, 'vs0')] + [(2 + 52 * k, 'int') for k in range(6)])
        line = 0; franjas = []
        for (l, e) in ev + [(LINES, 'fin')]:
            if l > line:
                m.ticks_to_stop = TICKS_LINE * (l - line)
                m.run()
                line = l
            if e == 'vs1': self.vsync = True
            elif e == 'vs0': self.vsync = False
            elif e == 'int':
                if m.iff1: m.on_handle_active_int()
                franjas.append((list(self.crtc), list(self.ink), self.mode))
        self.frame += 1
        return franjas


def pinta(mem, crtc, ink, mode):
    """Pinta una pantalla completa con un juego de registros del CRTC (solo modo 0)."""
    r1, r6, r9 = crtc[1] or 40, crtc[6] or 25, (crtc[9] & 31) + 1
    ma = (crtc[12] << 8 | crtc[13])
    base = (ma >> 12 & 3) * 0x4000; off = (ma & 0x3FF) * 2
    w = r1 * 2; h = r6 * r9
    img = np.zeros((h, w * 2), np.uint8)
    for fila in range(r6):
        for ra in range(r9):
            y = fila * r9 + ra
            for x in range(w):
                a = base + ((off + fila * w + x) & 0x7FF) + ra * 0x800
                img[y, 2 * x:2 * x + 2] = LUT[mem[a & 0xFFFF]]
    pal = np.array([HW[0x40 | (ink[i] & 31)] for i in range(16)], np.uint8)
    return pal[img]


def main():
    sna = sys.argv[1] if len(sys.argv) > 1 else os.path.join(RAIZ, 'ref', 'out', 'profa2_en.sna')
    secs = float(sys.argv[2]) if len(sys.argv) > 2 else 5
    out = sys.argv[3] if len(sys.argv) > 3 else os.path.join(RAIZ, 'ref', 'out', 'emu.png')
    keys = []
    if len(sys.argv) > 4 and sys.argv[4]:
        for k in sys.argv[4].split(','):
            f, fila, bit = k.split(':')
            f0, f1 = (f.split('-') + [f])[:2] if '-' in f else (f, f)
            keys.append((int(f0), int(f1), int(fila), int(bit)))
    cpc = CPC(sna, keys)
    for _ in range(int(secs * 50)):
        franjas = cpc.run_frame()
    mem = bytes(cpc.m.memory[0:0x10000])
    print('PC=%04X SP=%04X tras %d fotogramas' % (cpc.m.pc, cpc.m.sp, cpc.frame))
    # una imagen por cada juego distinto de (crtc, tintas): así se ve el marcador y el juego aunque el render no sea exacto
    vistos, imgs = [], []
    for c, ink, mode in franjas:
        clave = (c[1], c[6], c[9], c[12], c[13], tuple(ink[:16]))
        if clave in vistos: continue
        vistos.append(clave)
        print('franja: R1=%d R6=%d R9=%d R12=%02X R13=%02X modo=%d' % (c[1], c[6], c[9], c[12], c[13], mode))
        imgs.append(pinta(mem, c, ink, mode))
    wmax = max(i.shape[1] for i in imgs)
    sep = np.full((4, wmax, 3), 128, np.uint8)
    tiras = []
    for i in imgs:
        t = np.zeros((i.shape[0], wmax, 3), np.uint8); t[:, :i.shape[1]] = i
        tiras += [t, sep]
    total = np.concatenate(tiras[:-1])
    Image.fromarray(total).resize((total.shape[1] * 2, total.shape[0] * 2), Image.NEAREST).save(out)
    print('guardado', out)


if __name__ == '__main__':
    main()
