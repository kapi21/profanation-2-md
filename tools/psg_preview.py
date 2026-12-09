"""Escucha en el PC la música en PSG (SN76489) que genera export_md_sound.py: ref/out/psg_ingame.bin y psg_menu.bin
(7 bytes por fotograma a 50 Hz: 3 tonos u16 con periodo en los bits 0-9 y atenuación en los 10-13, y 1 byte de ruido)
-> ref/out/psg_ingame.wav y psg_menu.wav. Es un modelo sencillo (ondas cuadradas, 2 dB por paso, ruido LFSR de 16 bits),
no BlastEm: sirve para comparar el sonido a oído, no para ajustar niveles.
Uso: python tools/psg_preview.py
"""
import os
import wave
import numpy as np

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SALIDA = os.path.join(RAIZ, 'ref', 'out')
CLK, FS = 3579545, 44100


def render(datos):
    n = len(datos) // 7
    por_cuadro = FS // 50
    sal = np.zeros(n * por_cuadro, dtype=np.float64)
    fase = [0.0, 0.0, 0.0]
    lfsr, ruido_fase, ruido_val = 0x8000, 0.0, 1.0
    for i in range(n):
        f = datos[i * 7:i * 7 + 7]
        t = np.arange(por_cuadro)
        mezcla = np.zeros(por_cuadro)
        for c in range(3):
            w = f[2 * c] | (f[2 * c + 1] << 8)
            per, att = w & 1023, (w >> 10) & 15
            if att < 15 and per > 0:
                hz = CLK / (32 * per)
                ph = fase[c] + t * hz / FS
                mezcla += np.where((ph % 1.0) < 0.5, 1.0, -1.0) * 10 ** (-2 * att / 20)
                fase[c] = (fase[c] + por_cuadro * hz / FS) % 1.0
            else:
                fase[c] = 0.0
        nz = f[6]
        att = nz >> 4
        if att < 15:
            hz = CLK / (512 << (nz & 3 if (nz & 3) < 3 else 2))
            amp = 10 ** (-2 * att / 20)
            for k in range(por_cuadro):
                ruido_fase += hz / FS
                while ruido_fase >= 1.0:
                    ruido_fase -= 1.0
                    bit = (lfsr ^ (lfsr >> 3)) & 1 if nz & 4 else lfsr & 1
                    lfsr = (lfsr >> 1) | (bit << 15)
                    ruido_val = 1.0 if lfsr & 1 else -1.0
                mezcla[k] += ruido_val * amp
        sal[i * por_cuadro:(i + 1) * por_cuadro] = mezcla
    sal /= max(1e-9, np.abs(sal).max())
    return (sal * 0.5 * 32767).astype('<i2')


def main():
    for nombre in ('ingame', 'menu'):
        ruta = os.path.join(SALIDA, 'psg_%s.bin' % nombre)
        wav = render(open(ruta, 'rb').read())
        with wave.open(os.path.join(SALIDA, 'psg_%s.wav' % nombre), 'wb') as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(FS); w.writeframes(wav.tobytes())
        print('psg_%s.wav: %.1f s' % (nombre, len(wav) / FS))


if __name__ == '__main__':
    main()
