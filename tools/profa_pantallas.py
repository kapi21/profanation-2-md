"""Pantallas de Profanation 2 leídas de la memoria del original ensamblado (port de Pinta_Pantalla, H Pantallas-Tiles.asm).

Los datos (MAPA_PANTALLAS, MAPA_STILES, tiles en #5000/#6000) se leen de la RAM del snapshot de referencia después de que
el arranque del juego haya generado las tablas (Genera_Mapa, Genera_Stiles), así no hay que reinterpretar el ensamblador.

Formato (confirmado leyendo el código):
- PANTALLA_XX: 4 bytes de navegación (izq, der, arr, aba). Luego la lista de supertiles, o 255 + puntero a una lista común.
  Lista: tipo (bit 7 = pintar en espejo) y pares x,y (bit 7 de y = último par de ese tipo); acaba en 255.
- Supertile (MAPA_STILES[tipo & 127]): cabecera (bit 7 = juego de tiles 2, bits 6-4 ancho, bits 3-0 alto) y ancho*alto tiles.
- Tile: número n -> tile n-1 del juego (#5000 o #6000), 16 bytes = 8 filas de 2 bytes en el orden 0,1,3,2,6,4,5,7.
- Durezas: 2 bits por tile (<DUREZAS_TOTAL total, <DUREZAS_MATAN matan, si no vacío) en MAPA_DUREZAS[y + col/4].
- Fondo: BYTE_FONDO_PANTALLA = #FF (tinta 15).
- Tramas_PuzzlesP1 pinta supertiles extra en algunas pantallas antes de la lista (ver TRAMAS).
"""
import numpy as np
from cpc import LUT

ANCHO_PX, ALTO_PX = 256, 128              # coordenadas de pantalla del original (x en cuartos de byte, y en líneas)
DUREZAS_TOTAL, DUREZAS_MATAN = 136, 143
BIT_TOTAL, BIT_MATAN, BIT_VACIO = 1, 2, 0
ORDEN_FILAS = (0, 1, 3, 2, 6, 4, 5, 7)    # fila de pantalla de cada fila guardada del tile
TINTA_FONDO = 15


def resto_par(c):
    """Par de bits de la columna c en su byte de durezas. El original lo saca con SRL E / RLA dos veces, que deja los
    dos bits invertidos (columnas 1 y 2 de cada grupo de 4 cambiadas). Lee_Durezas hace lo mismo, así que se compensa."""
    return ((c & 1) << 1) | ((c >> 1) & 1)


def dureza(durezas, col, fila):
    """Dureza lógica (BIT_*) de la celda (col, fila), leyendo los bytes como Lee_Durezas."""
    return (durezas[fila * 8 + (col >> 2)] >> ((3 - resto_par(col)) * 2)) & 3


def w16(mem, a):
    return mem[a] | mem[a + 1] << 8


def tile_pens(mem, juego, n):
    """Tile n (1..) del juego 5/6 -> array 8x4 de tintas (pixeles de modo 0)."""
    a = (juego << 12) + (((n - 1) & 0xFF) << 4)
    t = np.zeros((8, 4), np.uint8)
    for k in range(8):
        fila = ORDEN_FILAS[k]
        b0, b1 = mem[a + 2 * k], mem[a + 2 * k + 1]
        t[fila] = [LUT[b0][0], LUT[b0][1], LUT[b1][0], LUT[b1][1]]
    return t


class Pantalla:
    def __init__(self):
        self.pens = np.full((ALTO_PX, ANCHO_PX // 2), TINTA_FONDO, np.uint8)   # 128x128 pixeles de modo 0
        self.celdas = [[None] * 32 for _ in range(16)]                         # (juego, tile, espejo) o None = fondo
        self.durezas = bytearray(128)
        self.nav = None
        self.fuera_rejilla = []

    def asigna_dureza(self, x, y, tile, objeto=False):
        c = (x & 0xFF) >> 3
        idx = y + (c >> 2)
        resto = resto_par(c)
        if tile < DUREZAS_TOTAL: b = BIT_TOTAL
        elif tile < DUREZAS_MATAN: b = BIT_MATAN
        else: b = BIT_VACIO
        if objeto: b = 3
        sh = (3 - resto) * 2
        if idx < len(self.durezas):
            self.durezas[idx] = (self.durezas[idx] & ~(3 << sh) & 0xFF) | (b << sh)

    def pon_tile(self, mem, juego, tile, x, y, espejo):
        t = tile_pens(mem, juego, tile)
        if espejo: t = t[:, ::-1]
        h = min(8, ALTO_PX - y); w = min(4, ANCHO_PX // 2 - x // 2)
        self.pens[y:y + h, x // 2:x // 2 + w] = t[:h, :w]
        if x & 7 or y & 7:
            self.fuera_rejilla.append((x, y))     # no encaja en un tile de MD (medio tile desplazado)
        else:
            self.celdas[y // 8][x // 8] = (juego, tile, espejo)

    def supertile(self, mem, hl, x, y, espejo=False, objeto=False):
        """Pinta_Supertile1_HL / Pinta_Supertile1_HL_Rotado."""
        cab = mem[hl]
        juego = 6 if cab & 0x80 else 5
        ancho, alto = (cab >> 4) & 7, cab & 15
        hl += 1
        if espejo: x = (x + (ancho - 1) * 8) & 0xFF
        for _ in range(alto):
            c = x
            for _ in range(ancho):
                tile = mem[hl]
                self.asigna_dureza(c, y, tile, objeto)
                if c != 255: self.pon_tile(mem, juego, tile, c, y, espejo)
                if espejo: c = 255 if c == 0 else c - 8
                else: c = 255 if c >= ANCHO_PX - 8 else c + 8
                hl += 1
            y += 8
            if y >= ALTO_PX: break


def stiles(mem, sym, tipo):
    return w16(mem, sym['MAPA_STILES'] + 2 * (tipo & 0x7F))


def pinta_pantalla(mem, sym, n, tramas=True, variante=None):
    """Devuelve la Pantalla n tal como la deja el original al acabar los supertiles (fin_stiles_pp).
    variante (0-3, Pas_Interrupcion & 3 al empezar la partida) elige el puzle al azar de las pantallas 4, 8, 9 y 11 como
    Inicializa_tramas_aleatorias; None = lo que haya en memoria (dstile_pantallaN)."""
    p = Pantalla()
    if tramas: tramas_puzzles(mem, sym, n, p, variante)
    a = w16(mem, sym['MAPA_PANTALLAS'] + 2 * n)
    p.nav = tuple(mem[a:a + 4]); a += 4
    if mem[a] == 255:
        a = w16(mem, a + 1)
    while mem[a] != 255:
        tipo = mem[a]; a += 1
        while True:
            x, y = mem[a], mem[a + 1]; a += 2
            p.supertile(mem, stiles(mem, sym, tipo), x, y & 0x7F, espejo=bool(tipo & 0x80))
            if y & 0x80: break
    return p


# Tramas_PuzzlesP1: (pantalla, supertile, y, x). Las 4 primeras salen de punteros (dstile_pantallaN) que
# Inicializa_tramas_aleatorias elige al azar al empezar la partida (puzle de colores): en la MD será lógica de juego.
TRAMAS = [
    (4, 'DSTILE_PANTALLA4', 0x60, 0x18), (8, 'DSTILE_PANTALLA8', 0x30, 0xD0),
    (9, 'DSTILE_PANTALLA9', 0x00, 0x20), (11, 'DSTILE_PANTALLA11', 0x00, 0xA8),
    (19, 'DSTILE_T1', 0x00, 0x48), (20, 'DSTILE_T4', 0x60, 0xA0), (23, 'DSTILE_T3', 0x10, 0x30),
    (25, 'DSTILE_T2', 0x48, 0x10), (32, 'DSTILE_T2', 0x60, 0xC8), (33, 'DSTILE_T3', 0x60, 0x68),
    (34, 'DSTILE_T1', 0x00, 0x00), (36, 'DSTILE_T3', 0x60, 0x08), (43, 'DSTILE_T1', 0x08, 0xC0),
    (54, 'DSTILE_T3', 0x20, 0xC0),
]


PANTALLAS_AZAR = (4, 8, 9, 11)          # dstile_pantalla4/8/9/11: los 4 primeros punteros de los datos sig*_ibm_data
# Inicializa_tramas_aleatorias: Pas_Interrupcion & 3 = 1 -> sig_ibm_data, 2 -> sig0, 3 -> sig1, 0 -> sig2 (36 bytes
# copiados sobre dstile_pantalla4...; aquí solo cuentan los 4 primeros punteros, el resto es de objetos).
DATOS_AZAR = {1: 'SIG_IBM_DATA', 2: 'SIG0_IBM_DATA', 3: 'SIG1_IBM_DATA', 0: 'SIG2_IBM_DATA'}


def puntero_azar(mem, sym, n, variante):
    """Supertile del puzle al azar de la pantalla n (4, 8, 9 u 11) con la variante 0-3."""
    return w16(mem, sym[DATOS_AZAR[variante]] + 2 * PANTALLAS_AZAR.index(n))


def tramas_puzzles(mem, sym, n, p, variante=None):
    for pant, fuente, y, x in TRAMAS:
        if pant != n: continue
        if not fuente.startswith('DSTILE_PANTALLA'): hl = sym[fuente]
        elif variante is None: hl = w16(mem, sym[fuente])
        else: hl = puntero_azar(mem, sym, n, variante)
        p.supertile(mem, hl, x, y)
