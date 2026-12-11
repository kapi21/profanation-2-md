<h1 align="center">Profanation 2 MD</h1>
<p align="center"><b>Port no oficial para Sega Mega Drive / Genesis de <i>Profanation 2: Escape from Abu Simbel</i> (Amstrad CPC)</b></p>

<p align="center"><b>Español</b> · <a href="README.en.md">English</a></p>

<p align="center">
  <img src="https://img.shields.io/badge/Sega-Mega_Drive_%2F_Genesis-0060A8?logo=sega&logoColor=white" alt="Sega Mega Drive / Genesis">
  <img src="https://img.shields.io/badge/Original-Amstrad_CPC_2017-C1272D" alt="Original de Amstrad CPC (2017)">
  <img src="https://img.shields.io/badge/Probado_en-consola_real-2EA44F" alt="Probado en consola real">
</p>
<p align="center">
  <img src="https://img.shields.io/badge/C-Motorola_68000-A8B9CC?logo=c&logoColor=white" alt="C para Motorola 68000">
  <img src="https://img.shields.io/badge/SGDK-2.11-1D4ED8" alt="SGDK 2.11">
  <img src="https://img.shields.io/badge/Python-herramientas-3776AB?logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Sonido-PSG-8E44AD" alt="Sonido por PSG">
  <img src="https://img.shields.io/badge/Licencia-GPL_v3-blue" alt="Licencia GPL v3">
  <a href="https://github.com/kapi21/profanation-2-md/releases/tag/final"><img src="https://img.shields.io/badge/Descarga-versi%C3%B3n_final-success?logo=github&logoColor=white" alt="Descarga"></a>
</p>

<p align="center"><img src="docs/img/cover.png" alt="Profanation 2 MD: carátula de 4MHz con el «MD» y el logo de Kapitostes" width="420"></p>

<p align="center">
  <img src="docs/img/screenshot_carga.png" alt="Pantalla de carga con el MD" width="400">
  <img src="docs/img/screenshot_titulo.png" alt="Pantalla de título" width="400">
</p>
<p align="center">
  <img src="docs/img/screenshot_juego1_selva.png" alt="Partida en la zona de la selva" width="400">
  <img src="docs/img/screenshot_juego3_hielo.png" alt="Partida en la zona del hielo" width="400">
</p>
<p align="center">
  <img src="docs/img/screenshot_juego4_fuego.png" alt="Partida en la zona del fuego" width="400">
  <img src="docs/img/screenshot_pausa_mapa.png" alt="Mapa de la zona en la pausa" width="400">
</p>

Port no oficial para **Sega Mega Drive** de *Profanation 2: Escape from Abu Simbel* (Amstrad CPC, 2017), la secuela del juego más difícil de la historia. Es fiel al original en mecánica y datos: la lógica sale de su código fuente, y cada parte se ha comprobado contra el original ejecutado en un emulador. Se prueba en consola real con una Mega EverDrive Pro.

Es un proyecto de aficionado, publicado con el permiso de 4MHz. No es un producto de 4MHz.

## 💾 Descarga

Página del juego en itch.io: **[kapitostes.itch.io/profanation-2-md](https://kapitostes.itch.io/profanation-2-md)**

En la [release final](https://github.com/kapi21/profanation-2-md/releases/tag/final):

| Archivo | Contenido |
|---|---|
| `profanation-2-md.bin` | ROM de 512 KB con SRAM, para Mega Drive / Genesis (cartucho flash tipo EverDrive) y emuladores |
| `profanation-2-md-source.zip` | Código fuente (GPL v3), con los datos ya generados y el código del original |

Probado en consola real (Mega EverDrive Pro) y en BlastEm. En una EverDrive, vuelve a su menú con RESET antes de apagar para que se guarde la SRAM.

## 🎮 Características

- 🗺️ Las **54 pantallas** del original, con sus enemigos, objetos, puzles y el final.
- 🎵 Música y efectos por el **chip PSG** de la consola (tres tonos y ruido, como el AY del CPC); cada efecto suena en el mismo canal que en el original.
- 📼 Presentación, la **pantalla de carga** del disco original (con el «MD» sobre el logo), título, **intro** y **final**.
- ✨ **MODO MD** opcional: fundidos con ondulación y brillo en el logo del menú. Desactivado, el menú se ve como el original.
- 🧭 **Mapa** de la zona en la pausa.
- 🌍 Textos en **español e inglés**.
- 💾 Opciones, zonas liberadas y final visto guardados en la **SRAM**.

## 🕹️ Controles

| Botón | Acción |
|---|---|
| **Izquierda / derecha** | Andar |
| **A** | Salto corto (con dirección, también en diagonal) |
| **B** | Salto largo (con dirección, también en diagonal) |
| **Arriba / abajo** | En *modo CPC* saltan como en el original; en *modo MD* no hacen nada |
| **START** o **C** | Pausa con el mapa de la zona |

## 🛠️ Cómo compilar

Hace falta [SGDK 2.11](https://github.com/Stephane-D/SGDK) en `C:\SGDK` y Python 3.

- **Desde el zip del código fuente:** trae los datos ya generados. Basta con `md\build.bat`, que deja la ROM en `md\out\rom.bin` y escribe la cabecera con `tools\fix_rom_header.py`.
- **Desde el repositorio:** los datos (`md/src/*_data.c`) no están en git. Se generan con `tools/export_md_*.py` a partir del disco y del código del original, que se descargan de la web de 4MHz.

Las pruebas de la lógica en PC (sin SGDK) se lanzan con `md\tests\run.bat`.

## 🏆 Créditos

**Juego original** (Amstrad CPC, 2017, [4MHz](https://www.4mhz.es/juegos/profanation-2-escape-from-abu-simbel/)): Javier García Navarro (JGNavarro), código y motor; LordFred, diseño y gráficos; McKlain, música y efectos; Sad1942, pantalla de carga; Lorena Azpiri, ilustración de portada.

**Versión Mega Drive:** Kapitostes, 2026, hecha con ayuda de Claude (Anthropic) y SGDK.

El juego original, con su código fuente, se descarga de la web de sus autores, [4MHz](https://www.4mhz.es).

Código de terceros: reproductor de música **Arkos Tracker** de Targhan, que usa el original (la música de la versión Mega Drive sale de un port a Python de su reproductor), y driver **MSU-MD** de Krikzz ([krikzz/msu-md](https://github.com/krikzz/msu-md), licencia MIT), que permite cargar la ROM por USB en la EverDrive con el juego en marcha.

## 📜 Licencia

**GPL v3**, como el original. Todos los derechos del juego original son de sus autores. La carátula usa la ilustración de Lorena Azpiri con su autorización.
