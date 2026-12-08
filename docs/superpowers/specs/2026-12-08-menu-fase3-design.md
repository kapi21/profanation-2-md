# Menú, fase 3: la intro

Fecha: 8-dic-2026. Fases del menú: ver `2026-12-06-menu-fase1-design.md`.

## Qué y para qué
Portar la intro del original (`H Intro.asm`, salas 27-29). Se ve entera la primera vez que se arranca el juego y después se puede repetir desde «ver intro» en el título.

## Fuera de esta fase
El final del original (fase 4), el modo atracción (que salga sola tras un rato en el título) y extras de MODO MD dentro de la intro.

## Decidido por Jaime
- **Primera vez:** tras la presentación (KAP / 4MHz) y antes del título sale la intro. No se puede saltar de golpe: **A** pasa solo la pantalla o el telegrama en curso, como en la intro de OPA. Start, B y C no hacen nada.
- Al terminar queda marcada como vista en la SRAM.
- **Desde «ver intro»:** **Start** vuelve al título. A sigue pasando de una en una.

## Secuencia (la del original)
1. «1985» sobre negro.
2. «TEMPLO DE RAMSES II» / «TEMPLE OF RAMSES II».
3. Sala 27, telegrama, tanda 1 (`Texto_Intro1`), con el desplazamiento del original (ventana de 31 letras).
4. Telegrama, tanda 2 (`Texto_Intro2`).
5. Terremoto sobre la sala 27.
6. Siete créditos, alternando las salas 28 y 29: Abu cae por la pantalla (atraviesa los suelos, como en el original), salen tres líneas de texto a un lado, espera y fundido. Abu alterna entre X=12 y X=48, y el texto va al lado contrario. Orden: `Texto_Intro3, 4, 5, 6, 7, 71, 72`.
7. Vuelta al título.

Textos en ES o EN según las opciones, sacados del original. Suena la música del menú de principio a fin, sin reiniciarse al pasar al título. Sin efectos de sonido.

## Qué hace A (propuesta, sin confirmar)
- Un paso por pulsación (por flanco; mantenerlo no encadena).
- En los pasos 1, 2 y 6 pasa a la pantalla siguiente.
- En el telegrama acaba la tanda en curso. No hay «completar el texto» como en OPA, porque el texto se desplaza y no cabe entero en pantalla.
- El terremoto (poco más de un segundo) y los fundidos no se cortan.

## Enfoques
- **Elegido:** módulo `intro.c` sin SGDK que lleva el guion cuadro a cuadro (paso, texto, posición de Abu, qué se pide pintar), con pruebas en PC; el pintado, en la parte de SGDK.
- Descartado: secuencia seguida que bloquea, como `animPuerta`. Algo más corta, pero sin pruebas en PC, y las reglas de salto son justo lo que conviene probar.

## SRAM
Marca propia de 4 bytes (`INTR`) en los bytes 8-11, libres y fuera del bloque `PRF2`. Así no cambia el formato de las opciones y `opGuarda` no la borra. Sin marca se considera no vista. Se escribe solo al terminar la intro: si se apaga a medias, vuelve a salir. Las SRAM ya guardadas (la de la consola de Jaime) la verán una vez.

## Cambios en lo que hay
- Título: JUGAR / OPCIONES / **VER INTRO** (`TX_VER_INTRO` ya existe).
- `export_md_room.py`: exportar las salas 27-29 (hoy excluidas).
- `export_md_textos.py`: añadir los textos de la intro. Parte están en `H Data.asm` (hoy no lo lee) y los créditos son tres cadenas separadas por 255 (hoy corta en la primera).
- El desplazamiento de créditos de `menus.c` pasa a admitir cualquier cadena.
- La intro carga sus tiles (salas y Abu) y el menú recarga los suyos al volver.
- Las pruebas que saltan presentación y título (`TEST_GAME`) saltan también la intro. Modo nuevo `TEST_INTRO`.

## Comprobaciones
- Pruebas en PC: orden de los pasos, reglas de A y Start en la primera vez y en la repetición, marca de SRAM.
- Salas 27-29 comparadas con el original (`check_pantallas.py`).
- Tiempos (esperas, desplazamiento, terremoto, caída) medidos en el emulador del original; los del código son estimaciones.
- El código va en la rama `menu-fase3`; a `master` y a GitHub solo tras la prueba en consola y el visto bueno de Jaime (como en la fase 1).

## A criterio de quien lo haga
Nombres, reparto de tiles y traducción de las coordenadas del CPC a tiles.
