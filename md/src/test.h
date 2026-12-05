// Modos de prueba por -D (build.bat "EXTRA_FLAGS=-DTEST_...") y limpia.bat antes y despues.
// En el shell de SGDK los parentesis rompen la orden: combinar bits como numero (0x000A = abajo + derecha).
//   TEST_PAD=n        mando simulado (bits BUTTON_*): BlastEm no recibe teclas si otra ventana esta delante
//   TEST_SALA=n TEST_X=n TEST_Y=n   empezar en la pantalla n del original, en (X en bytes, Y en lineas)
//   TEST_VARIANTE=n   puzle de colores de las pantallas 4, 8, 9 y 11 (0-3, Pas_Interrupcion & 3) en vez de al azar
//   TEST_LOOP        ejemplo: congela el bucle tras el primer frame (para capturas con capture_blastem.ps1)
// Ideas de Toki y OPA: TEST_SECTION=n (empezar en una seccion), TEST_X/TEST_Y (posicion), invulnerable,
// TEST_JUMP_AT=n, LAG_METER (frames perdidos y reparto por subsistema).
#pragma once

#ifdef TEST_PAD
#define READ_PAD()  ((u16)(TEST_PAD))
#else
#define READ_PAD()  JOY_readJoypad(JOY_1)
#endif
