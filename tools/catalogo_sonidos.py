"""Catálogo de sonidos: catalogo/sonidos.html, una sola página con los audios dentro (datos del original: fuera de git).

Los audios «CPC» salen del reproductor Arkos del original (OPA_SMS/tools/arkos.py) con el AY sintetizado aquí (cuadrada +
ruido): son una referencia, no una grabación. La muerte de la Mega Drive va por el PSG y se sintetiza desde sus datos; los
demás efectos y la música de la MD son FM y no se simulan (se oyen en consola).

Uso:  py -3.11 tools/catalogo_sonidos.py
"""
import base64, io, os, struct, sys, wave

sys.path.insert(0, r'C:\@MIS PROYECTOS\OPA_SMS\tools')
import arkos
import importlib.util

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_spec = importlib.util.spec_from_file_location('profa_snd', os.path.join(RAIZ, 'tools', 'export_md_sound.py'))
snd = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(snd)

SR, OS = 22050, 8

# (cuándo suena, nota)
EFECTOS = [
    ('Al saltar (los cuatro saltos).', ''),
    ('Al morir.', 'En la MD es la versión reforzada, un extra que no está en el original.'),
    ('Cuando la gota termina de caer.', ''),
    ('Al abrirse una puerta.', 'El original lo pide por su número (4), no por el nombre.'),
    ('Al activarse la piedra que cae.', 'El original también lo pide al morir por un puzle, pero por un fallo suyo ahí no suena nunca.'),
    ('Al coger un objeto.', ''),
    ('En los puzles, el teletransporte a la zona 2 y los menús.', ''),
    ('No suena nunca.', 'El original lo pide al aterrizar, pero un fallo suyo lo impide. El port lo respeta.'),
]
TITULOS = ['Salto', 'Muerte', 'Gota', 'Abrir puerta', 'Plataforma / piedra', 'Coger objeto', 'Selección', 'Suelo']


def amp(v):
    """Volumen del AY (0-15, 3 dB por paso)."""
    return 0.0 if v <= 0 else 10 ** (-(15 - v) * 3 / 20)


def sintetiza(cuadros):
    """cuadros: por fotograma (50 Hz), ([(Hz del tono o None, ruido sí/no, amplitud)], Hz del ruido)."""
    out, fases, lfsr, t = [], [0.0] * 3, 0x4000, 0.0
    muestras = SR // 50
    for voces, hz_ruido in cuadros:
        for _ in range(muestras):
            s = 0.0
            for _ in range(OS):
                t += hz_ruido / (SR * OS)
                while t >= 1:
                    t -= 1
                    lfsr = (lfsr >> 1) | (((lfsr ^ (lfsr >> 3)) & 1) << 16)
                bit = lfsr & 1
                for c, (hz, ruido, a) in enumerate(voces):
                    if not a:
                        continue
                    alto = 1
                    if hz is not None:
                        fases[c] = (fases[c] + hz / (SR * OS)) % 1.0
                        if hz < 20000:                  # por encima no se oye (el original lo usa como silencio)
                            alto = fases[c] < 0.5
                        elif not ruido:
                            continue
                    if ruido:
                        alto = alto and bit
                    if hz is not None or ruido:
                        s += a if alto else -a
            out.append(s / OS)
    return out


def voz(r, vol, c):
    per = r[2 * c] | (r[2 * c + 1] << 8)
    tono = not (r[7] >> c) & 1
    ruido = not (r[7] >> (c + 3)) & 1
    a = amp(vol[c]) if tono or ruido else 0.0
    return (62500 / max(per, 1) if tono else None, ruido, a)


def hz_ruido(r):
    return 62500 / max(r[6] & 31, 1)


def cpc_efecto(i, ch, nota):
    sg = arkos.load(os.path.join(snd.FUENTE, 'musica', 'Pro2-FX.bin'))
    p = arkos.Player(sg); p.init_sfx(); p.sfx_play(ch, i + 1, 15, nota)
    cuadros = []
    while p.sfx[ch]['instr'] and len(cuadros) < 600:
        r = p.frame()
        cuadros.append(([voz(r, p.vol, ch)], hz_ruido(r)))
    return cuadros


def cpc_musica(nombre):
    """Una vuelta entera de la canción (hasta que cierra el bucle)."""
    sg = arkos.load(os.path.join(snd.FUENTE, 'musica', nombre))
    p = arkos.Player(sg); p.init_music()
    cuadros = []
    while len(cuadros) < 20000:
        r = p.frame()
        if p.song_loops == 2:
            break
        cuadros.append(([voz(r, p.vol, c) for c in range(3)], hz_ruido(r)))
    return cuadros


def md_psg(datos):
    """Efecto de la MD que va al PSG: 4 bytes por fotograma (periodo u16, atenuación, ruido)."""
    cuadros = []
    for k in range(0, len(datos), 4):
        n = datos[k] | (datos[k + 1] << 8)
        att, nz = datos[k + 2], datos[k + 3]
        a = lambda x: 0.0 if x >= 15 else 10 ** (-x * 2 / 20)
        cuadros.append(([(3579545 / (32 * max(n, 1)), False, a(att)), (None, True, a(nz >> 4))],
                        3579545 / (512 << (nz & 3))))
    return cuadros


def audio(cuadros, escala):
    x = sintetiza(cuadros) + [0.0] * (SR // 10)
    b = io.BytesIO()
    with wave.open(b, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes(struct.pack('<%dh' % len(x), *(int(max(-1, min(1, v * escala)) * 32767) for v in x)))
    return '<audio controls preload="none" src="data:audio/wav;base64,%s"></audio>' % base64.b64encode(b.getvalue()).decode()


def segundos(n):
    return ('%.1f s' % (n / 50)).replace('.', ',')


def main():
    md = snd.efectos()
    filas = []
    for i, (ch, nota) in enumerate(snd.sonidos()):
        cpc = cpc_efecto(i, ch, nota)
        cuando, apunte = EFECTOS[i]
        psg = snd.FX_PATCH[i] == snd.FX_PSG
        como = 'Tono y ruido del PSG' if psg else 'FM (timbre %d) y ruido del PSG' % snd.FX_PATCH[i]
        sonido_md = audio(md_psg(md[i][2]), 0.35) if psg else '<span class="gris">en consola</span>'
        filas.append('<tr><td>%d</td><td><b>%s</b><br><span class="gris">SND_%s</span></td><td>%s%s</td><td>%s<br>%s</td>'
                     '<td>%s<br>%s<br><span class="gris">%s</span></td></tr>'
                     % (i + 1, TITULOS[i], snd.NOMBRES[i].upper(), cuando,
                        '<br><span class="gris">%s</span>' % apunte if apunte else '',
                        segundos(len(cpc)), audio(cpc, 0.35), segundos(md[i][1]), sonido_md, como))
    musicas = []
    for titulo, cuando, fich in (('Menú', 'Presentación y menús.', 'Pro2-Menu.bin'),
                                 ('Partida', 'Durante el juego.', 'Pro2-Ingame.bin')):
        cuadros = cpc_musica(fich)
        musicas.append('<tr><td><b>%s</b></td><td>%s</td><td>%s</td><td>%s</td></tr>'
                       % (titulo, cuando, segundos(len(cuadros)), audio(cuadros, 0.2)))
    html = """<!doctype html><html lang="es"><head><meta charset="utf-8"><title>PROFA-MD: catálogo de sonidos</title><style>
body{font:15px/1.4 system-ui,sans-serif;margin:24px;background:#16161a;color:#eee}
table{border-collapse:collapse;width:100%%;margin-bottom:28px}
td,th{border-bottom:1px solid #333;padding:8px;text-align:left;vertical-align:top}
.gris{color:#999;font-size:13px}audio{height:32px;width:220px}
</style></head><body><h1>Catálogo de sonidos</h1>
<p class="gris">Los audios «CPC» están sintetizados desde los datos del original; sirven de referencia, no son una grabación.
Los efectos y la música FM de la Mega Drive no se simulan aquí.</p>
<h2>Efectos</h2><table><tr><th>Nº</th><th>Efecto</th><th>Cuándo suena</th><th>CPC</th><th>Mega Drive</th></tr>
%s</table><h2>Música</h2><table><tr><th>Canción</th><th>Cuándo</th><th>Una vuelta</th><th>CPC</th></tr>
%s</table></body></html>""" % ('\n'.join(filas), '\n'.join(musicas))
    os.makedirs(os.path.join(RAIZ, 'catalogo'), exist_ok=True)
    ruta = os.path.join(RAIZ, 'catalogo', 'sonidos.html')
    with open(ruta, 'w', encoding='utf-8') as f:
        f.write(html)
    print(ruta, os.path.getsize(ruta) // 1024, 'KB')


if __name__ == '__main__':
    main()
