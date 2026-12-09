"""Deja la cabecera de la ROM de Mega Drive en orden tras compilar: nombre del juego y copyright (md/src/boot/rom_head.c es
de SGDK y esta fuera de git, asi que se escriben aqui), direccion final de la ROM (0x1A4) = tamano - 1 y checksum (0x18E) =
suma de las palabras de 16 bits desde 0x200 hasta el final (algunos emuladores y flashcarts avisan si no cuadra).
Uso: python tools/fix_rom_header.py ports/md/out/rom.bin   (lo llama ports/md/build.bat)"""
import struct, sys

p = sys.argv[1]
d = bytearray(open(p, 'rb').read())
if len(d) & 1: d.append(0)

# Cabecera: copyright (16 bytes en 0x110) y nombre nacional y exterior (48 bytes en 0x120 y 0x150), rellenos con espacios.
# Va antes del checksum, que suma desde 0x200 pero conviene que la cabecera quede ya completa.
CABECERA = ((0x110, 16, '(C)KAP  2026.DEC'),
            (0x120, 48, 'PROFANATION 2: ESCAPE FROM ABU SIMBEL'),
            (0x150, 48, 'PROFANATION 2: ESCAPE FROM ABU SIMBEL'))
for ofs, n, texto in CABECERA:
    assert len(texto) <= n, texto
    d[ofs:ofs + n] = texto.ljust(n).encode('ascii')
d[0x1A4:0x1A8] = struct.pack('>I', len(d) - 1)
s = sum(struct.unpack('>%dH' % ((len(d) - 0x200) // 2), bytes(d[0x200:]))) & 0xFFFF
d[0x18E:0x190] = struct.pack('>H', s)
open(p, 'wb').write(d)
print(f"cabecera: fin de ROM 0x{len(d) - 1:06X}, checksum 0x{s:04X}")
