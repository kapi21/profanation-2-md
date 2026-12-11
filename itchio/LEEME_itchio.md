# Página de itch.io (borrador) — qué poner en cada campo

**Estado:** BORRADOR. No publicar, ni subir la ROM, hasta que 4MHz dé el permiso por escrito (acordado el 9-dic-2026: primero permiso a 4MHz, y que digan si hay que pedirlo a alguien más). Mientras, la página puede quedar en **Draft** o **Restricted**.

En itch.io: **Dashboard → Create new project**.

## Datos del proyecto

| Campo | Valor |
|---|---|
| **Title** | Profanation 2 MD |
| **Project URL** | `profanation-2-md` |
| **Short description or tagline** | EN: *Unofficial Mega Drive / Genesis port of Profanation 2 (Amstrad CPC, 2017)* (máx. ~100 caracteres) |
| **Classification** | Games |
| **Kind of project** | Downloadable |
| **Release status** | In development (cambiar a Released al publicar) |
| **Pricing** | No payments (gratis). Sin donaciones. |

## Archivos (Uploads)

**Todavía no hay archivos que subir.** `archivos/` está fuera de git (ahí puede haber ROMs de prueba, que no se publican). Cuando 4MHz dé el permiso, subir la ROM compilada (`md\out\rom.bin`, 512 KB, como `profanation-2-md.bin`) y el código fuente (`profanation-2-md-source.zip`, que hay que generar sin datos extraídos del original). Sin permiso, la página no lleva archivos.

## Descripción

Abre `descripcion_es.html` o `description_en.html` en el navegador, **Ctrl+A**, copia y pega en **Description**. Los dos idiomas: primero el inglés y debajo el español. El comentario «BORRADOR» del principio no sale en la página.
Al recibir el permiso de 4MHz, añadir la frase «Publicado con el permiso de 4MHz» (hay un comentario en cada HTML con el sitio).

## Detalles

| Campo | Valor |
|---|---|
| **Genre** | Action (y, si deja otro, Platformer) |
| **Tags** | `sega-genesis`, `mega-drive`, `homebrew`, `retro`, `amstrad-cpc`, `port`, `platformer`, `pixel-art`, `8-bit` |
| **Custom noun** | ROM |
| **Languages** | English, Spanish |
| **Inputs** | Gamepad / Joystick |
| **Links** | https://www.4mhz.es/juegos/profanation-2-escape-from-abu-simbel/ (el original) |
| **License** | **No marcar todavía.** Su web dice que los fuentes son libres y piden que se les mencione; no es una licencia formal. Marcar la que 4MHz confirme por escrito. |
| **Asset license** | no marcar (gráficos y música son de 4MHz) |

## Imágenes

| Dónde | Archivo |
|---|---|
| **Cover image** (630×500) | `portada_630x500.png` (carátula de 4MHz con «MD», como la de OPA) |
| **Edit theme → Banner** | `banner_960x300.png` |
| **Screenshots** | Primero la carátula vertical `caratula_md_1024.png` (729×1024, con «MD» y logo KAP; no cabe como Cover image, que es 630×500). Después `capturas/` (640×480, de BlastEm, en este orden): `carga.png` (la pantalla de carga con el MD), `titulo.png`, `juego1_selva.png`, `juego2_selva.png`, `juego3_hielo.png`, `juego4_fuego.png`, `pausa_mapa.png`. Las de las pantallas 20, 33 y 51 salen del modo desarrollo (invulnerable) con la línea «dev / pant» tapada en negro. |

**Ojo:** la ilustración de portada es de Lorena Azpiri (según la web de 4MHz). Mencionarla en los créditos y pedir su permiso junto con el de 4MHz.

## Tema de la página (Edit theme), sugerencia retro

- Background: `#0b0f1a`
- Background image: `fondo_1920x1200.png` (las estatuas de la carátula en los laterales, oscurecidas y fundidas con `#0b0f1a`), **centrada, sin repetir y fija** (*Fixed / Don't repeat / Center*). Se regenera con `python tools\make_itchio_background.py`.
- Text: `#e6edf3` · Links: `#ff5a3c` · Buttons: `#c1272d`
- Fuente de títulos: una pixelada si la ofrece el editor (p. ej. *Press Start 2P*).

## Regenerar portada y banner

```powershell
python tools\make_itchio_art.py
```
