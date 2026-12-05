# Análisis del código original (2026-12-01)

Rutas relativas a `original/Source-English-Spanish/Source-English-Spanish/`. Revisión de solo lectura; nada compilado ni ejecutado. Los datos de «Contenido» se contaron con un script; las referencias a líneas concretas vienen de una revisión automática y conviene confirmarlas al usarlas.

## Identificación
- Título: **Profanation 2: Escape from Abu Simbel** (`H Data.asm`, textos de la intro).
- Créditos (`H DataSup.asm`): gráficos LordFred, código JGNavarro, música McKlain. Año 2017.
- Dedicatoria a Alfonso Azpiri (`H Data.asm`).
- Plataforma: Amstrad CPC, modo 0 (16 tintas).
- Idiomas: inglés por defecto; castellano con `Espanol equ 1` (`H DataSup.asm`).
- Licencia: no se encontró ninguna.

## Contenido
127 archivos: 22 `.asm`, 53 `.txt`, 52 `.bin`. 14.669 líneas de ensamblador.

| Carpeta | Archivos | Bytes | Qué es |
|---|---|---|---|
| raíz | 23 | | Código y `Cómo Compilar.txt` |
| `Pant/` | 52 | 69.586 | Pantallas como listas de `DB`: 47 de zona, menú, final y 3 de intro |
| `sprites/` | 44 | 10.416 | Sprites en binario |
| `tiles/` | 2 | 8.096 | Juegos de tiles (zonas 1 y 3) |
| `marcador/` | 1 | 4.096 | Marcador |
| `musica/` | 3 | 2.112 | Menú, juego y efectos (Arkos Tracker) |
| `cargador/` | 2 | 878 | Tablas |

Pantallas por zona: templo 13, selva 13, hielo 12, fuego 9.

## Compilación
WinAPE: F3, File > Open `winape-wrapper.asm`, F9 (`Cómo Compilar.txt`). Sin Makefile ni generación de `.dsk`/`.cdt`. Las 117 referencias `incbin`/`read` tienen su archivo (sin distinguir mayúsculas).

Sin referencia desde el código: `cargador/TABLAS-1.bin`, `abu_muerte-der`, `abu_muerte-izq`, `gota2_cae`, `gota2_explosion`, `gota2_nace` y `rayo3`.

## Módulos
| Archivo | Líneas | Función |
|---|---|---|
| `H Ppal.asm` | 273 | Principal e inclusión de módulos |
| `H Tablas.asm` | 597 | Arranque (`start`) y generación de tablas |
| `H Constantes.asm` | 362 | Parámetros y mapa de memoria |
| `H Prota.asm` | 798 | Jugador: física y estados |
| `H Malos.asm` | 531 | Enemigos |
| `H Statics.asm` | 1186 | Objetos, puertas y llaves |
| `H Colisiones.asm` | 74 | Colisiones |
| `H Pantallas-Tiles.asm` | 1662 | Pintado de pantallas, supertiles y durezas |
| `H Graficas.asm` | 855 | Fondos y volcado |
| `H Sprites.asm` | 550 | Sprites |
| `H Interrupciones.asm` | 787 | Interrupciones, CRTC |
| `H Intro.asm` | 344 | Intro y menú |
| `H Marcador.asm` | 321 | Marcador |
| `H TecSoundOtros.asm` | 469 | Teclado y efectos |
| `H Data.asm` | 1941 | Variables, tintas, textos y tipos |
| `H DataSup.asm` | 122 | Idioma |
| `H Binarios.asm` | 641 | Binarios y 22 definiciones de pantalla |
| `H Bloques1KB.asm` | 859 | 33 definiciones de pantalla |
| `H ArkosTrackerPlayer_CPC_MSX.asm` | 2242 | Reproductor Arkos Tracker 1.01 |

## Formatos
- Mapa: 32 x 16 celdas; 126+1 supertiles; durezas de 2 bits (`H Constantes.asm`).
- Pantalla (`H Binarios.asm`): navegación, lista de supertiles hasta 255, enemigos hasta 255, objetos hasta 255.
- Constantes: `NUMERO_PANTALLAS` 55+1, `NUMERO_OBJETOS` 66; 9 vidas.
- Enemigos y trampas: pájaros, hachas, gotas, lápidas, anillos, bolas, cucarachas, piedras, rayos, flechas, arañas, pirañas, serpientes, momias, escorpiones, pinchos y guiños (`CAMELOT`, `PHANTIS`).

## Para un port a Mega Drive (estimación sin verificar)
- Motor, dibujo, controles y sonido son de Z80/CPC: hay que reescribirlos.
- Datos de pantallas legibles y reutilizables con un conversor.
- Gráficos y música solo en binario (sin originales editables ni `.aks`); en Operation Alexandra se partió también de binarios. Comprobar que los conversores sirven.
- Los textos usan codificación y fuente propias.
