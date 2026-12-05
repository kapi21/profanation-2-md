"""Datos del Amstrad CPC comunes a las herramientas: las 32 tintas hardware y el orden de bits del modo 0.

La tabla de OPA (OPA_SMS/tools/cpc_render.py) no tiene #50-#52 porque Operation Alexandra no las usa; Profanation 2 usa
#52 (verde intenso). Valores con niveles 0/128/255; #4F = magenta pastel (la tabla antigua de OPA lo tenía mal).
"""
import numpy as np

HW = {
    0x40: (128, 128, 128), 0x41: (128, 128, 128), 0x42: (0, 255, 128), 0x43: (255, 255, 128),
    0x44: (0, 0, 128), 0x45: (255, 0, 128), 0x46: (0, 128, 128), 0x47: (255, 128, 128),
    0x48: (255, 0, 128), 0x49: (255, 255, 128), 0x4A: (255, 255, 0), 0x4B: (255, 255, 255),
    0x4C: (255, 0, 0), 0x4D: (255, 0, 255), 0x4E: (255, 128, 0), 0x4F: (255, 128, 255),
    0x50: (0, 0, 128), 0x51: (0, 255, 128), 0x52: (0, 255, 0), 0x53: (0, 255, 255),
    0x54: (0, 0, 0), 0x55: (0, 0, 255), 0x56: (0, 128, 0), 0x57: (0, 128, 255),
    0x58: (128, 0, 128), 0x59: (128, 255, 128), 0x5A: (128, 255, 0), 0x5B: (128, 255, 255),
    0x5C: (128, 0, 0), 0x5D: (128, 0, 255), 0x5E: (128, 128, 0), 0x5F: (128, 128, 255),
}


def mode0_lut():
    """byte de VRAM -> (pixel izquierdo, pixel derecho). Orden p0b0 p1b0 p0b2 p1b2 p0b1 p1b1 p0b3 p1b3 (bit 7 a 0)."""
    lut = np.zeros((256, 2), np.uint8)
    for b in range(256):
        lut[b, 0] = ((b >> 7) & 1) | (((b >> 3) & 1) << 1) | (((b >> 5) & 1) << 2) | (((b >> 1) & 1) << 3)
        lut[b, 1] = ((b >> 6) & 1) | (((b >> 2) & 1) << 1) | (((b >> 4) & 1) << 2) | (((b >> 0) & 1) << 3)
    return lut


LUT = mode0_lut()


def paleta(tintas):
    """Lista de 16 tintas hardware (#40-#5F) -> array (16, 3) RGB."""
    return np.array([HW[0x40 | (t & 31)] for t in tintas], np.uint8)
