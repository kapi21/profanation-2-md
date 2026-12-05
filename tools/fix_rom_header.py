"""Deja la cabecera de la ROM de Mega Drive en orden tras compilar: direccion final de la ROM (0x1A4) = tamano - 1 y checksum (0x18E) =
suma de las palabras de 16 bits desde 0x200 hasta el final (algunos emuladores y flashcarts avisan si no cuadra).
Uso: python tools/fix_rom_header.py ports/md/out/rom.bin   (lo llama ports/md/build.bat)"""
import struct, sys

p = sys.argv[1]
d = bytearray(open(p, 'rb').read())
if len(d) & 1: d.append(0)
d[0x1A4:0x1A8] = struct.pack('>I', len(d) - 1)
s = sum(struct.unpack('>%dH' % ((len(d) - 0x200) // 2), bytes(d[0x200:]))) & 0xFFFF
d[0x18E:0x190] = struct.pack('>H', s)
open(p, 'wb').write(d)
print(f"cabecera: fin de ROM 0x{len(d) - 1:06X}, checksum 0x{s:04X}")
