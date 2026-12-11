<h1 align="center">Profanation 2 MD</h1>
<p align="center"><b>Unofficial Sega Mega Drive / Genesis port of <i>Profanation 2: Escape from Abu Simbel</i> (Amstrad CPC)</b></p>

<p align="center"><a href="README.md">Español</a> · <b>English</b></p>

<p align="center">
  <img src="https://img.shields.io/badge/Sega-Mega_Drive_%2F_Genesis-0060A8?logo=sega&logoColor=white" alt="Sega Mega Drive / Genesis">
  <img src="https://img.shields.io/badge/Original-Amstrad_CPC_2017-C1272D" alt="Amstrad CPC original (2017)">
  <img src="https://img.shields.io/badge/Tested_on-real_hardware-2EA44F" alt="Tested on real hardware">
</p>
<p align="center">
  <img src="https://img.shields.io/badge/C-Motorola_68000-A8B9CC?logo=c&logoColor=white" alt="C for Motorola 68000">
  <img src="https://img.shields.io/badge/SGDK-2.11-1D4ED8" alt="SGDK 2.11">
  <img src="https://img.shields.io/badge/Python-tools-3776AB?logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Sound-PSG-8E44AD" alt="PSG sound">
  <img src="https://img.shields.io/badge/License-GPL_v3-blue" alt="GPL v3 license">
  <a href="https://github.com/kapi21/profanation-2-md/releases/tag/final"><img src="https://img.shields.io/badge/Download-final_version-success?logo=github&logoColor=white" alt="Download"></a>
</p>

<p align="center"><img src="docs/img/cover.png" alt="Profanation 2 MD: 4MHz box art with «MD» and the Kapitostes logo" width="420"></p>

<p align="center">
  <img src="docs/img/screenshot_carga.png" alt="Loading screen with MD" width="400">
  <img src="docs/img/screenshot_titulo.png" alt="Title screen" width="400">
</p>
<p align="center">
  <img src="docs/img/screenshot_juego1_selva.png" alt="Gameplay in the jungle zone" width="400">
  <img src="docs/img/screenshot_juego3_hielo.png" alt="Gameplay in the ice zone" width="400">
</p>
<p align="center">
  <img src="docs/img/screenshot_juego4_fuego.png" alt="Gameplay in the fire zone" width="400">
  <img src="docs/img/screenshot_pausa_mapa.png" alt="Zone map on the pause screen" width="400">
</p>

Unofficial **Sega Mega Drive** port of *Profanation 2: Escape from Abu Simbel* (Amstrad CPC, 2017), the sequel to the hardest game in history. It is faithful to the original in mechanics and data: the logic comes from its source code, and each part has been checked against the original running in an emulator. It is tested on real hardware with a Mega EverDrive Pro.

This is a fan project, published with the permission of 4MHz. It is not a 4MHz product.

## 💾 Download

Game page on itch.io: **[kapitostes.itch.io/profanation-2-md](https://kapitostes.itch.io/profanation-2-md)**

In the [final release](https://github.com/kapi21/profanation-2-md/releases/tag/final):

| File | Contents |
|---|---|
| `profanation-2-md.bin` | 512 KB ROM with SRAM, for Mega Drive / Genesis (flash cartridge such as an EverDrive) and emulators |
| `profanation-2-md-source.zip` | Source code (GPL v3), with the data already generated and the original's source |

Tested on real hardware (Mega EverDrive Pro) and in BlastEm. On an EverDrive, return to its menu with RESET before turning off so the SRAM is saved.

## 🎮 Features

- 🗺️ The **54 screens** of the original, with their enemies, objects, puzzles and the ending.
- 🎵 Music and effects on the console's **PSG chip** (three tones and noise, like the CPC's AY); each effect plays on the same channel as in the original.
- 📼 Presentation, the original disk's **loading screen** (with «MD» over the logo), title screen, **intro** and **ending**.
- ✨ Optional **MD MODE**: menu fades with a ripple effect and a glow on the logo. Off, the menu looks like the original.
- 🧭 Zone **map** on the pause screen.
- 🌍 Text in **Spanish and English**.
- 💾 Options, unlocked zones and ending seen saved to **SRAM**.

## 🕹️ Controls

| Button | Action |
|---|---|
| **Left / right** | Walk |
| **A** | Short jump (with direction, also diagonal) |
| **B** | Long jump (with direction, also diagonal) |
| **Up / down** | In *CPC mode* they jump as in the original; in *MD mode* they do nothing |
| **START** or **C** | Pause with the zone map |

## 🛠️ Building

You need [SGDK 2.11](https://github.com/Stephane-D/SGDK) in `C:\SGDK` and Python 3.

- **From the source zip:** the data is already generated. Just run `md\build.bat`; the ROM ends up in `md\out\rom.bin` and the header is written by `tools\fix_rom_header.py`.
- **From the repository:** the data (`md/src/*_data.c`) is not in git. It is generated with `tools/export_md_*.py` from the original's disk and source code, downloadable from the 4MHz website.

The PC logic tests (no SGDK needed) run with `md\tests\run.bat`.

## 🏆 Credits

**Original game** (Amstrad CPC, 2017, [4MHz](https://www.4mhz.es/en/games/profanation-2-escape-from-abu-simbel/)): Javier García Navarro (JGNavarro), code and engine; LordFred, design and graphics; McKlain, music and effects; Sad1942, loading screen; Lorena Azpiri, cover illustration.

**Mega Drive version:** Kapitostes, 2026, made with help from Claude (Anthropic) and SGDK.

The original game, with its source code, can be downloaded from its authors' website, [4MHz](https://www.4mhz.es).

Third-party code: the **Arkos Tracker** music player by Targhan, used by the original (the Mega Drive music comes from a Python port of its player), and Krikzz's **MSU-MD** driver ([krikzz/msu-md](https://github.com/krikzz/msu-md), MIT license), which lets the EverDrive load ROMs over USB while the game is running.

## 📜 License

**GPL v3**, like the original. All rights to the original game belong to its authors. The cover uses Lorena Azpiri's illustration with her permission.
