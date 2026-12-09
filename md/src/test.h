// Modos de prueba por -D (build.bat "EXTRA_FLAGS=-DTEST_...") y limpia.bat antes y despues.
// En el shell de SGDK los parentesis rompen la orden: combinar bits como numero (0x000A = abajo + derecha).
//   TEST_PAD=n        mando simulado (bits BUTTON_*): BlastEm no recibe teclas si otra ventana esta delante
//   TEST_SALA=n TEST_X=n TEST_Y=n   empezar en la pantalla n del original, en (X en bytes, Y en lineas)
//   TEST_DEV          arranca en modo desarrollo (god mode, «DEV» y numero de pantalla; START+izq/der cambia de pantalla)
//   TEST_DEVSALTOS    mando simulado: START+derecha una vez por segundo (con TEST_DEV, recorre las pantallas)
//   TEST_VARIANTE=n puzle de colores de las pantallas 4, 8, 9 y 11 (0-3, Pas_Interrupcion & 3) en vez de al azar
//   TEST_PUZ2        muestra en la fila de abajo variante, tramas y solucion del puzle 2 (pantalla 26)
//   TEST_FINAL       la puerta final (objeto 63) ya abierta: la pantalla 53 enseña el objeto final
//   TEST_LLAVES      las llaves de la zona 1 ya cogidas: tocar una trama abre su puerta
//   TEST_TITULO      arranca en el titulo, sin la presentacion ni la intro
//   TEST_INTRO       la intro como la primera vez (presentacion e intro), sin leer ni escribir la marca de la SRAM
//   TEST_ZONAS=n     zonas liberadas (bit 0 selva, 1 hielo, 2 fuego): JUGAR pasa por elegir zona
//   TEST_OPCIONES    arranca en la pantalla de opciones (sin presentacion)
//   TEST_MODOMD      MODO MD en el menu (ondulacion y brillo del logo);  TEST_ONDA: el titulo ondulando sin parar
//   TEST_VIDAS1      la partida empieza con una vida (sin vidas vuelve al titulo)
//   TEST_AUTO        mando simulado: A cada 6 s y derecha el resto (con TEST_VIDAS1: titulo -> partida -> titulo)
//   TEST_IDIOMA_EN   textos en ingles (sin tocar la SRAM)
//   TEST_SONG_MENU   la musica del menu en la partida;  TEST_VOL=n  volumen de musica y efectos (0-7)
//   TEST_SONIDO      arranca en el editor de efectos (easter egg); START vuelve al titulo
//   MUSICA_FM        la musica (partida y menu) en FM como antes; por defecto va en los 3 tonos del PSG (como el AY del original)
//   EFECTOS_FM       los efectos en FM (canales 4-5; solo la muerte en el PSG) como antes; por defecto todos van en el tono del PSG
//                    que usan en el original. Con los dos flags, el sonido de antes. Tras cambiarlos: limpia.bat antes y despues.
//   TEST_PAUSA       abre la pausa (mapa) sola a los 2 s de partida;  TEST_PAUSA_CIERRA: y la cierra a los 3 s
//   TEST_PAUSA_SALIR=n  pausa sola y salir al menu: 1 = se queda en la confirmacion, 2 = si (con TEST_AUTO, desde el titulo)
//   TEST_LOOP        ejemplo: congela el bucle tras el primer frame (para capturas con capture_blastem.ps1)
// Ideas de Toki y OPA: TEST_SECTION=n (empezar en una seccion), TEST_X/TEST_Y (posicion), invulnerable,
// TEST_JUMP_AT=n, LAG_METER (frames perdidos y reparto por subsistema).
#pragma once

// Los modos de prueba de la partida se saltan la presentacion y el titulo (empiezan jugando)
#if defined(TEST_SALA) || defined(TEST_PAD) || defined(TEST_DEV) || defined(TEST_DEVSALTOS) || defined(TEST_VARIANTE) || \
    defined(TEST_PUZ2) || defined(TEST_FINAL) || defined(TEST_LLAVES) || defined(TEST_LOOP) || defined(TEST_SONG_MENU) || \
    defined(TEST_VOL) || defined(TEST_MODO_MD) || defined(TEST_PAUSA)
#define TEST_GAME
#endif

#ifdef TEST_PAD
#define READ_PAD()  ((u16)(TEST_PAD))
#elif defined(TEST_AUTO)                    /* mando simulado: A unos cuadros cada 6 s (elige en el titulo), si no, derecha */
#define READ_PAD()  ((u16)((vtimer % 300 < 5) ? BUTTON_A : BUTTON_RIGHT))
#elif defined(TEST_DEVSALTOS)               /* con TEST_DEV: START+derecha 10 cuadros de cada 50, desde el cuadro 100 */
#define READ_PAD()  ((u16)((vtimer >= 100 && vtimer % 50 < 10) ? (BUTTON_START | BUTTON_RIGHT) : 0))
#else
#define READ_PAD()  JOY_readJoypad(JOY_1)
#endif
