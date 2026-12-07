# Editor de efectos en la ROM (diseño corto, 7-dic-2026)

## Para qué
Retocar los efectos en la consola y oírlos al momento, sin recompilar (idea del FM LAB de OPA). Más adelante, junto con
la pantalla de pruebas, será un easter egg.

## Enfoques
- **A. Mandos por efecto (elegido por Jaime):** tono, duración, volumen, ruido y timbre. Sirve para los 8 efectos,
  también la muerte (PSG).
- B. Taller de timbres como el de OPA: no cambia duración ni notas y no toca la muerte.
- C. A + B: más completo y bastante más trabajo.

## Pantalla (la de `-DTEST_SONIDO`, ampliada)
```
EFECTO    < 2 MUERTE >
TONO        +0          -12 a +12 semitonos
DURACION    100%        50 a 200, de 25 en 25
VOLUMEN     7           0 a 7 (7 = como ahora; solo baja)
RUIDO       SI          SI / NO
TIMBRE      --          0 a 6; «--» en los que van por el PSG
RESTABLECER             este efecto como estaba
GUARDAR                 en la memoria del cartucho
MUSICA      < NO >      NO / MENU / PARTIDA, para comparar niveles
```
Arriba/abajo elige fila, izquierda/derecha cambia, A o C suena el efecto (en RESTABLECER y GUARDAR, la acción), B calla.

## Cómo funciona
- Los datos de los efectos no cambian: los ajustes se aplican al reproducirlos (`sound.c`). Con los valores de partida
  suena exactamente igual que ahora.
- El cálculo (tono, duración, volumen) y el bloque de memoria van en un módulo sin SGDK, con pruebas en PC.
- Memoria: bloque propio (marca `SFX1` y suma), aparte de las opciones. El juego normal también lo lee; sin bloque o
  con la suma mal, valores de partida.
- El tono del ruido no cambia con TONO (el PSG solo tiene tres velocidades).

## Fuera
Editar nota a nota, retocar la música o los operadores FM, y el código del easter egg (después).

## Para dejar un cambio fijo
Jaime pasa los números de la pantalla y se meten en el exportador o en la tabla de valores de partida.
