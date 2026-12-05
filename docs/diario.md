# Diario de desarrollo — Profanation 2 en Mega Drive

Diario del port no oficial de *Profanation 2: Escape from Abu Simbel* (4MHz y LordFred, Amstrad CPC, 2017) a Sega Mega Drive. Se escribe sesión a sesión mientras se trabaja, pensado para poder enseñárselo a 4MHz si se decide, o guardarlo como memoria del proceso.

**Criterio de redacción:** hechos, decisiones y aprendizajes, en un tono que se pueda compartir. Sin datos personales ni rutas privadas. Todo lo que sale del original se reconoce como tal: el juego, el código, los gráficos y la música son de sus autores.

**Estado de los derechos:** el original no trae licencia. Este proyecto es **personal y privado**: el repositorio es privado, no se distribuye ninguna ROM ni ningún dato extraído del juego, y no se publicará nada sin permiso escrito de 4MHz.

---

## 2026-12-05 — Primera sesión: del código original a Abu andando en una Mega Drive real

**Punto de partida.** Un zip con el código fuente del juego (ensamblador Z80, sintaxis de WinAPE/Maxam). No había versión de Mega Drive anunciada. Se decidió empezar solo en local, con repositorio privado, y dejar para más adelante el mensaje de petición de permiso a 4MHz.

**Método.** El mismo que en otros ports del autor del proyecto: el código original manda; la lógica se porta a módulos de C sin dependencias de la consola, que se prueban en PC contra el comportamiento del original; un cambio cada vez; cada versión se prueba en una consola real antes de dar nada por bueno.

**Qué se hizo, en orden:**

1. **El original, ejecutable en un PC.** Se ensambló el código fuente con rasm (con la evaluación de expresiones de Maxam, como WinAPE) y se montó un emulador mínimo de CPC en Python para ejecutar el resultado, con teclado, música (chip AY) y la pantalla partida del juego (zona de juego arriba y marcador abajo, con interrupciones y cambios de CRTC a mitad de imagen). Con eso se puede jugar a la intro, el menú y la partida sin tocar el original, y comparar cualquier dato interno.
2. **Las pantallas.** Se portó la rutina que dibuja cada pantalla (supertiles formados por tiles, con espejo y tramas extra para los puzles) y las durezas de colisión, y se comprobó contra el original: **55 de 55 pantallas idénticas**, píxel a píxel y dureza a dureza. Hallazgo curioso: el original guarda las durezas con las columnas 1 y 2 de cada grupo de cuatro intercambiadas, y las lee igual, así que se compensó al leerlas.
3. **Primera ROM.** Cada tile del CPC (4×8 píxeles de modo 0, con el píxel doble de ancho) equivale exactamente a un tile de 8×8 de la Mega Drive. La zona de juego (256×128) cabe entera en la pantalla H32 sin recortar ni escalar. Primera ROM en la consola: la pantalla inicial con sus colores.
4. **El protagonista (Abu).** Se grabaron trazas del original (13 secuencias, unos 1.000 pasos de la rutina que actualiza al prota: andar, caer, aterrizar, saltos corto y largo a los dos lados, choque con paredes, muerte) y se portó la lógica a C, con la misma estructura que el ensamblador. La prueba en PC reproduce las trazas paso a paso: **996 de 996 idénticos**. Se respetó un fallo del original (el efecto de sonido de aterrizar nunca suena por una bandera mal usada).
5. **Abu en pantalla.** Se exportaron sus frames (214 de 214 dibujos idénticos al original en una comprobación sobre el emulador), la muerte con las tintas en blanco y los fundidos de entrada.
6. **Marcador.** La imagen del marcador (logo, icono de Abu, rollo de objetos) más las vidas, con su paleta propia como en el original.
7. **Controles y estilo.** Dos modos, que se cambian con un botón: *modo CPC* (colores originales y la cruceta salta, como el original) y *modo MD* (paleta algo suavizada y solo saltan los botones A y B). El juego indica el modo en pantalla con la tipografía del propio juego y lo recuerda al apagar. Se probó y descartó un sombreado de media sala.
8. **Cambio de pantalla.** Seis salas conectadas, con el mismo proceso del original: fundido a negro, pantalla nueva, Abu entra por el lado contrario y fundido de entrada.

**Qué se aprendió del original (y vale la pena decir):**
- El prota solo se actualiza un cuadro de cada tres: el ritmo del juego lo marcan las interrupciones, no el reloj.
- El código está limpio y bien separado: eso ha hecho posible portarlo rutina a rutina.
- Hay detalles cuidados (la rejilla de durezas en 2 bits por tile, las tablas de salto por pasos) que se han mantenido tal cual.

**Estado al cerrar el día.** Prototipo 1 completo y probado en una Mega Drive real con Mega EverDrive: Abu anda, salta y muere, en seis pantallas conectadas, con marcador y vidas.

**Siguiente.** Más pantallas (los puzles de colores al azar y dos pantallas con piezas a medio tile), objetos, enemigos, sonido y menú.
