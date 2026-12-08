# Menú, fase 2: pausa con mapa y salir al menú (diseño)

_8-dic-2026. Fase acordada el 6-dic (ver `2026-12-06-menu-fase1-design.md`). Jaime pidió que el diseño lo propusiera Claude. Aprobado por Jaime el 8-dic._

## Para qué
El original no tiene mapa ni pausa (su ESC termina la partida). Es un extra de la MD para no perderse en las zonas y poder dejar una partida sin apagar la consola. El mapa orienta; no es una guía de soluciones.

## Qué se ve
Una sola pantalla de pausa, a pantalla completa, que se abre con **C** o con **Start**:

```
            templo
      [ mapa de la zona ]      salas visitadas en miniatura,
                               la actual con marco que parpadea
         - continuar
           salir al menu
```

- **Mapa:** solo la zona actual. Cada sala visitada es una miniatura de 32×16 px sacada de sus durezas (1 px por tile): paredes y suelos de un color, lo que mata en rojo, el hueco en oscuro. Las salas sin visitar no salen.
- **Posición:** la que dan las salidas de cada sala (templo y selva 5×5, hielo 4×3, fuego 4×8). La 52 no sale: ninguna salida lleva a ella.
- **Opciones:** `continuar` y `salir al menu`, con el cursor de la fase 1. B, C o Start continúan.
- **Salir al menú** pide confirmación (`no` / `si`, empieza en `no`), porque se pierde la partida. Fundido y al título; las zonas liberadas ya están en la SRAM.
- Textos en español e inglés según las opciones, con la tipografía del juego.
- Colores según la opción CPC / suavizados.

## Comportamiento
- Se abre solo con la partida en juego (no durante fundidos, puertas ni muertes).
- Con Start se abre **al soltar**, como la pausa de hoy: mantener Start 3 s sigue activando el modo desarrollo, y Start + izquierda/derecha sigue cambiando de sala.
- La lógica del juego queda parada. La música sigue, como hoy.
- Al continuar, la pantalla vuelve exactamente como estaba (sala con sus puertas abiertas y objetos cogidos, marcador, enemigos y Abu).
- Las salas visitadas se recuerdan durante la partida y se borran al empezar otra. No van a la SRAM: el juego no tiene «continuar partida».
- En modo desarrollo el mapa enseña la zona entera (para probar).

## No objetivos
- Marcar llaves, puertas u objetos en el mapa (se puede añadir después si se echa en falta).
- Ver el mapa de otras zonas, mover un cursor por el mapa.
- Extras del MODO MD en la pausa.
- Intro y final (fases 3 y 4).

## Antiobjetivos
- Nada que cambie la partida: `test_prota` 996/996 y los demás tests igual.
- Que al volver de la pausa falte o cambie algo en pantalla.
- Sin parpadeos al mover el cursor.

## Restricciones
- SGDK 2.11, H32 (256×224).
- La pantalla de pausa puede pisar en VRAM los tiles de las salas y recargarlos al volver. La zona más grande del mapa son ~300 tiles.
- Módulo sin SGDK (`mapa.c`) para las posiciones, las salas visitadas y la composición de las miniaturas, con pruebas en PC.
- Un cambio cada vez, probado en consola y con visto bueno de Jaime antes de cada commit.

## Enfoques
1. **Cajas unidas por líneas.** Lo más corto y se lee muy bien, pero todas las salas parecen iguales y orienta poco.
2. **Miniaturas de las salas (elegido).** Se reconoce cada sala por su forma. Sale de datos que ya están en la ROM; cuesta algo más (componer los tiles al abrir la pausa).
3. **Mapa completo con llaves y puertas desde el principio.** Es una guía: quita la exploración y las soluciones al azar.

Elijo el 2, y descubriendo las salas al pisarlas, para no estropear la exploración.

## Lo que queda al constructor
- Colores exactos del mapa, ritmo del parpadeo y filas de cada elemento.
- Si las posiciones se calculan al vuelo desde `room_nav` o se generan en el exportador.
- Modos de prueba (`TEST_PAUSA`, etc.).
