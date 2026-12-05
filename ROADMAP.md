# ROADMAP - Profanation 2 MD

Método del kit (`KAPITOSTES-KIT\LECCIONES.md`): el ASM del original manda; módulos sin SGDK con pruebas en PC; un cambio cada vez; prueba en consola y visto bueno de Jaime antes de cada commit.

## 0. Base (hecho el 5-dic-2026)
- [x] Plantilla SGDK, git local, `.gitignore`
- [x] Referencia del original con rasm (`tools/build_ref.py`) y ejecución en un Z80 emulado (`tools/ref_emu.py`)
- [x] `arkos.py` de OPA comprobado con la música del menú (86 % de fotogramas idénticos)
- [ ] Comparar la referencia de rasm con lo que ensambla WinAPE
- [x] Primer commit (`0e7a3d2`)

## 1. Referencia completa
- [x] Afinar `ref_emu.py`: juego + marcador compuestos (render lógico por interrupciones) y teclas para llegar al menú y jugar
- [x] Música de la partida en `check_arkos.py` (canal A coincide; B/C con efectos)
- [ ] Grabar partidas de referencia: RAM por fotograma de las variables del prota, los enemigos y la pantalla actual (como los replays de MAME en Toki)
- [ ] Explicar los fotogramas sueltos de `check_arkos.py` (byte bajo del tono) y comprobar los efectos (canales B/C en partida)

## 2. Extracción de datos (tools/ → md/res, fuera de git)
- [ ] Tiles (2 juegos de 4 KB, modo 0) y supertiles (126+1)
- [ ] 47 pantallas (`Pant/*.txt`) + navegación, enemigos y objetos de `H Binarios.asm` / `H Bloques1KB.asm`
- [ ] Sprites (44 binarios) y máscaras
- [ ] Marcador y fuente de texto propia (inglés y castellano)
- [ ] Paletas por zona (`TINTAS_JUEGO*`): presupuesto de 4 paletas de MD desde el principio
- [ ] Música y efectos: AY → FM con el método de OPA

## 3. Motor en SGDK
- [ ] Decidir resolución (H32 encaja con el área de juego de 256 px) y ritmo (50 pasos/s como OPA)
- [ ] Pintado de pantallas por supertiles y durezas
- [ ] Prota: física y estados (`H Prota.asm`), módulo con pruebas en PC
- [ ] Enemigos y trampas por tipo (`H Malos.asm`), objetos, puertas y llaves (`H Statics.asm`)
- [ ] Marcador, intro, menú, final
- [ ] Sonido

## 4. Cierre
- [ ] Permiso de 4MHz → si llega, publicación (itch.io + GitHub); si no, repo privado y como mucho vídeo
