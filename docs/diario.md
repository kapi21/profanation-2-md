# Diario de desarrollo — Profanation 2 en Mega Drive

Diario del port no oficial de *Profanation 2: Escape from Abu Simbel* (4MHz y LordFred, Amstrad CPC, 2017) a Sega Mega Drive. Se escribe sesión a sesión mientras se trabaja, pensado para poder enseñárselo a 4MHz si se decide, o guardarlo como memoria del proceso.

**Criterio de redacción:** hechos, decisiones y aprendizajes, en un tono que se pueda compartir. Sin datos personales ni rutas privadas. Todo lo que sale del original se reconoce como tal: el juego, el código, los gráficos y la música son de sus autores.

**Estado de los derechos:** el 11 de diciembre de 2026 4MHz confirmó que *Profanation 2* es GPL y dio permiso para publicar el port respetando esa licencia. El port se publica con GPL v3, con el código fuente.

---

## 2026-12-11 — Duodécima sesión: el permiso

**Luz verde.** 4MHz contestó: el juego es GPL, como *Operation Alexandra*, y mientras se respeten las condiciones de la licencia no hay problema. La ilustración de portada de Lorena Azpiri también queda autorizada.

**Preparar la publicación.** El port lleva ahora la licencia GPL v3 y un README en español e inglés con capturas, controles, cómo compilar y créditos. El código fuente se empaqueta en un zip que trae los datos ya generados y el código del original, y se comprobó que compila solo y da exactamente la misma ROM.

**Publicado.** Página de itch.io, repositorio público en GitHub (ahora `profanation-2-md`, como la página) y versión final con la ROM y el código, que se comprobó descargándola y compilándola de nuevo.

**Orden.** Las ROM de prueba antiguas pasaron a una carpeta aparte, y las notas sueltas a `docs/notas/`, sin borrar nada.

## 2026-12-09 (noche) — Undécima sesión: el sonido del CPC, la carga y el orden

**El sonido, por el chip que toca.** La música y los ocho efectos pasan del chip FM al PSG de la consola, el más parecido al AY del CPC: tres tonos y ruido, y cada efecto en el canal que usa el original. Probado en consola: «mucho más parecido al CPC». El FM sigue disponible al compilar.

**La pantalla de carga.** Detrás de «un juego de 4MHz» sale ahora la pantalla de carga del disco original, con el «MD» sobre el logo, y se comporta como las otras presentaciones. Usa 40 columnas para mantener la proporción del CPC.

**Un código para el modo de desarrollo.** Ya no se abre manteniendo START: hay que teclear una secuencia en el título.

**Permiso.** Jaime envió a 4MHz la solicitud de permiso por escrito, con franqueza sobre cómo se hizo el port; no se publica nada hasta que contesten.

**Detalles.** Los créditos de la intro que caen a la izquierda estaban casi fuera de pantalla y se desplazaron unas columnas hacia dentro. La portada de itch.io lleva el «MD» centrado y la página está al día con todo lo nuevo. El repositorio quedó ordenado (carpeta de trabajo, ramas ya fusionadas y lo que no debe subirse).

## 2026-12-09 — Décima sesión: el final y las comprobaciones

**El final del original.** La secuencia entera: la puerta abierta de la sala 53, los terremotos, Phantis y Camelot, la sala 55 y el «GAME OVER». Los textos y el guion salen del propio juego, con los tiempos medidos en el emulador. Quedó marcada en el cartucho: «ver final» solo aparece en el título cuando se ha llegado de verdad al final. Si Abu se queda sin vidas o se pulsa ESC, sale el cierre de «eres muy malo» del original. Probado en consola jugando de verdad, hasta coger la bombona.

**Dos detalles que solo se veían en la consola.** El fondo de la sala 53 salía con la puerta cerrada, y los sprites no cuadraban; y los textos se perdían sobre la imagen porque en la Mega Drive el fondo de las letras es transparente, así que ahora llevan fondo negro como en el original. También faltaba el «GAME OVER» final.

**Un secreto.** Con el código de siempre en el título se abre el editor de efectos de sonido, ya con la tipografía del juego. Mientras se tecleaba el código el cursor dejaba de sonar: se arregló.

**El original como juez.** Se compararon con el original, fotograma a fotograma, el movimiento de los enemigos de 46 salas, las colisiones de Abu con ellos y los cambios de pantalla en 51 salas (84 casos cada una, con saltos en diagonal y caídas). Cero diferencias. Cada comprobación se probó metiendo errores a propósito en el código, para saber que de verdad los detecta. De paso salió que la puerta cerrada de una sala cuenta como suelo y que el sprite en reposo depende de si el contador del juego es par o impar. También se revisaron las 18 llamadas a sonido del original: el port suena donde él suena, y respeta los dos sitios donde el original nunca llega a sonar (aterrizar y la pieza mala del puzle de la sala 13).

**Preparando la publicación.** Queda anotado en la hoja de ruta lo que haría falta si 4MHz da permiso: página de itch.io, README y el mensaje de solicitud. Además se escribió una guía reutilizable con el método y las herramientas de estos ports.

**La ROM ya se llama por su nombre.** La cabecera decía «SAMPLE PROGRAM»; ahora dice «PROFANATION 2: ESCAPE FROM ABU SIMBEL» y el copyright de este port. La ROM ocupa ya 512 KB.


## 2026-12-08 — Novena sesión: la intro

**La intro del original, entera.** El año, el templo, el telegrama que pasa sobre la estatua, el terremoto y los créditos mientras Abu cae por el pozo, hasta el recuerdo a Alfonso Azpiri. Los textos y las salas salen del propio juego, en español o en inglés, y suena la música del menú.

**Los tiempos.** Se midieron ejecutando el original en el emulador: unos 73 segundos en total, con una letra de telegrama cada 7 cuadros y la caída en menos de un segundo.

**Cómo se ve.** La primera vez que se arranca sale sola y solo se puede avanzar pantalla a pantalla con A. Cuando termina queda anotado en la memoria del cartucho, y desde el título se puede repetir con «ver intro», donde START vuelve al menú. Es una decisión de este port: en el original la intro se pide desde el menú.

Probada en el emulador y en la consola.

**La firma de la versión.** Al final de los créditos que pasan por el título se añade ahora «md version by kapitostes 2026», y el logo lleva un «MD»: grande en el título, centrado sobre las letras, y pequeño en el marcador, bajo el pergamino. El logo original no tiene M ni D, así que se dibujaron copiando sus colores. Son añadidos de este port.

## 2026-12-08 — Octava sesión: pausa y mapa

**Una pausa que el original no tenía.** En el CPC la tecla ESC daba la partida por terminada y no había mapa. En la Mega Drive, START o C abren ahora una pantalla con el mapa de la zona y dos opciones: continuar o salir al menú, que pide confirmación porque la partida se pierde.

**El mapa.** Cada sala aparece como una miniatura de 32×16 puntos, sacada de sus propias paredes, suelos y pinchos: un punto por cada casilla. Su sitio sale de las salidas de cada pantalla, y las cuatro zonas encajan en una rejilla sin choques. Las salas van apareciendo según se pisan y la actual parpadea. No marca llaves ni puertas: sirve para orientarse, sin dar las soluciones.

**Sin tocar la partida.** La pantalla de pausa se dibuja en la parte que no se ve y se enseña desplazando la imagen, así que al volver todo está como estaba, puertas abiertas incluidas.

Probado en el emulador y en la consola, y ya está en la rama principal.

## 2026-12-07 — Séptima sesión: afinar el sonido

**La muerte.** El efecto original termina con un chirrido muy agudo que, con la síntesis FM de la Mega Drive, no sonaba limpio. Pasó al generador de tonos secundario, de onda cuadrada como el chip del CPC. La versión fiel sonaba corta en la consola, así que quedó una versión alargada con una caída de tono: es un añadido de este port y no está en el original.

**Un editor de efectos.** La ROM de pruebas permite cambiar el tono, la duración, el volumen, el ruido y el timbre de cada efecto, oírlo al momento y guardarlo en la memoria del cartucho. La idea es esconderlo más adelante como secreto.

**Ajustes.** Probando con el mando quedaron un salto algo más agudo y con otro timbre, una muerte un poco más corta y todos los efectos más altos respecto a la música.

**Curiosidad del original.** El sonido de aterrizar está programado pero no llega a sonar nunca; el port lo respeta.

Probado en la consola.

## 2026-12-07 — Sexta sesión: el menú

**Presentación.** Al encender salen dos pantallas con fundido, como en las consolas de la época: el logo de Kapitostes con «presenta» y «un juego de» con el logo de 4MHz. Los textos van con la tipografía del propio Profanation 2. A, B o C pasan a la siguiente y START se las salta.

**El título, como en el original.** Es la sala del menú del juego, con sus dos gotas cayendo (sin sonido, como en el original) y los créditos pasando por la parte de arriba a su ritmo, medido en el emulador del original: un carácter cada siete cuadros. Una sorpresa: el logo de PROFANATION 2 no forma parte de esa sala; el original copia encima la imagen del marcador y borra unas filas. En lugar de reescribir esa rutina, el fondo del título se ha sacado del propio original en el emulador, y como las gotas se pintan sobre la pantalla, se combinan cinco capturas en momentos distintos para quedarse con el fondo limpio. En vez de las teclas 1, 2 y 3 hay una lista con cursor (JUGAR y OPCIONES) en las mismas filas del original, y suena la música del menú, convertida a FM igual que la de la partida.

**Elegir zona.** Si ya se han abierto zonas, al jugar se elige entre templo, selva, hielo y fuego, como en el menú que el original enseña en ese caso, con su texto de los puntos de control en los créditos. Una mejora de la Mega Drive: las zonas abiertas se guardan en la memoria del cartucho y no se pierden al apagar.

**Opciones.** Idioma (español o inglés, con los textos del original en los dos), volumen de la música y de los efectos (de 0 a 7), el orden de los botones de salto, si la cruceta también salta, colores del CPC o suavizados y el MODO MD. Todo se guarda en la memoria del cartucho. El botón C deja de cambiar el modo en la partida y queda libre para el mapa.

**MODO MD.** Con él activado, los fundidos del menú ondulan y un brillo recorre el logo cada pocos segundos, como en el port de *Operation Alexandra*.

**De la partida al título.** Al quedarse sin vidas o al llegar al final provisional se vuelve al título, y la partida siguiente empieza desde cero (objetos, vidas y la combinación al azar), conservando las zonas abiertas.

Todo esto se ha probado en el emulador y en la consola, y ya está en la rama principal.

## 2026-12-06 — Quinta sesión: la zona 2 empieza a tener objetos

**Objetos de la zona 2.** El exportador ya lee los objetos de las salas 1 a 54. Los de la zona 2 que cambian según la combinación al azar de la partida (diamante, mosca, bombona, cucaracha, hoz, omega, pájaro, dólar) llevan ahora una tabla con su dibujo para cada una de las cuatro combinaciones, igual que hace el original al arrancar.

**Teletransportes.** Los dos objetos de la sala 17 llevan a Abu a la sala 14, 15 o 16 según qué llaves queden por coger, como en el original. Probado en consola.

**El puzle 2 (sala 26).** Cuatro tramas que, al tocarlas (con 30 cuadros de margen), cambian el símbolo de encima: diamante, mosca, bombona y cucaracha. Un objeto de cierre comprueba la combinación; si acierta, sube la puerta y Abu pasa a la sala 32 con las dos primeras zonas liberadas, y si falla, muere. La solución es el orden en que aparecen esos símbolos en las salas 14, 19, 22 y 24, y depende de la combinación al azar de la partida. Un detalle del original que no se reproduce: al fallar, el código usa por error la tabla de las tramas como si fuera el objeto y acaba borrando casillas y desactivando un objeto cualquiera; aquí Abu solo muere y puede volver a intentarlo. Probado en consola.

**Una lección de método.** Durante las pruebas se vio que el script que envía la ROM no pasaba las opciones de prueba: las ROM que se mandaban a la consola no arrancaban donde se decía y la combinación salía al azar. Arreglado, y se añade un indicador opcional con los datos del puzle.

**El puzle 3 (sala 39).** Lo mismo con otros cuatro símbolos (hoz, omega, pájaro y dólar), que se dibujan más cerca de la trama. Si se acierta, sube una puerta estrecha en el borde izquierdo y Abu pasa a la sala 46 con las tres primeras zonas liberadas. Probado en consola.

**El final (sala 53).** El objeto final solo aparece cuando está abierta la puerta del fondo; al tocarlo desaparece y la partida acaba. De momento es un final provisional: el juego se congela, sale «END» y se reinicia al pulsar un botón. La secuencia del original (terremoto, textos que suben, los personajes de Camelot y Phantis, la pantalla 55 y «GAME OVER») necesita el sistema de textos del menú y queda para entonces. Con esto, todos los objetos de la zona 2 están portados.

**Sonido.** Se ha portado la música de la partida y los ocho efectos (salto, muerte, gota, abrir puerta, plataforma, coger, selección y suelo). El reproductor del original, de Arkos Tracker, se ejecuta fuera de la consola, a 50 Hz, y sus registros de sonido se convierten a los canales FM de la Mega Drive; en la consola solo se reproducen los datos ya calculados, con la música en tres canales FM y los efectos en otros dos para que no la corten. Probado en consola: la música y el bucle suenan bien, la gota quedó como referencia de volumen y se igualaron los demás efectos a ella. La muerte y la apertura de puerta suenan muy simples porque así son en el original. Idea para el menú de opciones: volumen de la música y de los efectos por separado.

**Las salas 34 y 38.** Eran las dos únicas con un bloque desplazado medio tile (4 píxeles) respecto a la rejilla de 8 de la Mega Drive. En lugar de mover el bloque, el exportador crea tiles nuevos con los píxeles ya combinados en las celdas que toca (8 en una sala, 5 en la otra), así que se ven exactamente como en el original. Con ellas ya están todas las salas de la 1 a la 54, menos las de la intro. Probado en consola.

**El menú, pensado antes de hacerlo.** Se ha diseñado con calma, al estilo del port de *Operation Alexandra*: pantallas de presentación al encender con la tipografía del propio juego, el título como en el original (su sala del menú, los créditos pasando por el marcador) pero con cursor, y una pantalla de opciones con idioma, volumen de música y de efectos, orden de los botones de salto y extras de Mega Drive. Irá en cuatro fases: menú y opciones; pausa con mapa y vuelta al menú; la intro; y el final completo, que se podrá volver a ver tras pasarse el juego.

**Siguiente.** La primera fase del menú.

---

## 2026-12-06 — Cuarta sesión: el puzle de la sala 13

**El puzle.** Cuatro piezas de colores (jarrón, ojo, triángulo y cruz) y un indicador que marca cuál toca. La pieza correcta desaparece y el indicador pasa al color siguiente; una incorrecta no se borra y despierta a tres enemigos (que aún no están portados). Con la cuarta se abre la puerta del fondo y Abu pasa a la sala 14, con la zona liberada. El orden de las piezas depende de la combinación al azar de la partida, igual que en las otras salas de colores. Un detalle del original que se respeta: el sonido de la pieza incorrecta nunca suena, por un fallo en las banderas del código.

**Las piedras.** Observando el original se vio que la piedra desmoronada, al acabar de caer, desaparece; el port la dejaba parada en pantalla. Corregido.

**Enemigos de patrulla.** Se han portado los enemigos que van y vienen (pájaro, hacha, bola, lápida, anillo, rayo, serpiente, momia, escorpión, cuca, araña y pirana): una sola rutina del original, con movimiento horizontal o vertical y, en la araña y la pirana, una pausa en cada giro. Los gráficos se sacan de la memoria del original, incluida la versión espejada para mirar a la izquierda, y los 4456 dibujos comprobados en el emulador salen iguales. El movimiento se ha comparado fotograma a fotograma con el original en las trece salas de la zona 1. Quedan gotas, pinchos y flechas.

**Las gotas.** Se forman, caen, salpican y vuelven a empezar, con el mismo ritmo que el original; el sonido de la gota se pide pero aún no suena. Un detalle del original: los sprites de 8 líneas se pintan seguidos, no intercalados como los de 16. Con ellas van 176 de los 220 enemigos de las salas 1-54; faltan pinchos y flechas.

**Los pinchos.** Salen, matan mientras dura la animación, bajan y se esconden. Un detalle que se vio en el original: en reposo no se ven en absoluto; el juego solo los dibuja mientras salen y bajan, y en el turno siguiente borra el fondo sin volver a pintarlos. El modo desarrollo ahora también hace invulnerable a Abu frente a los enemigos. Quedan las flechas.

**Las flechas.** Con ellas están ya todos los tipos de enemigo del original. La flecha espera escondida, se deja ver un instante, vuela y solo mata mientras vuela; luego se borra y vuelve a su sitio. Las que miran a la izquierda usan su propia versión espejada. 213 de los 220 enemigos de las salas 1-54 funcionan; los otros 7 son entradas nulas sin gráfico.

**Estado al cerrar.** Probado en consola. Pruebas en PC: prota 996/996, objetos 78/78, enemigos 15/15.

**Siguiente.** Jugar la zona 2 y el sonido.

---

## 2026-12-05 (noche) — Tercera sesión: objetos, piedras y puertas

**Todo el templo exportado.** Las pantallas 1 a 54 ya se convierten a la Mega Drive (menos las de la intro y dos salas con piezas a medio tile, que quedan para más adelante). Jugando solo se llega a la zona 1. Al buscar cómo se pasa a la siguiente, se vio que en el original no se cambia de zona por los bordes: hay que resolver puzles, y los puzles dependen de los objetos. Por eso esta sesión se ha dedicado a los objetos.

**Los objetos de la zona 1.** Cada sala guarda hasta cinco objetos (llaves, cerraduras de colores, puertas y las piezas del puzle de la sala 13), cada uno con una rutina que lo pinta y otra que actúa al tocarlo. Se han portado tal cual, y las trece salas con sus objetos salen idénticas al original, píxel a píxel y en las zonas sólidas. Al coger una llave, esta pasa a uno de los dos huecos del rollo de papiro del marcador.

**El primer enemigo: las piedras que se deshacen.** En la sala 1, la llave solo se alcanza pisando unas piedras que se desmoronan. Se ha portado ese enemigo con el mismo reparto de tiempos del original: cada enemigo se actualiza un cuadro de cada dos, en dos grupos de tres. Dos piedras grabadas cuadro a cuadro en el original se reproducen sin ninguna diferencia.

**Las puertas.** Al tocar una cerradura de colores con su llave en el marcador, la llave desaparece y la puerta se abre: sube línea a línea mientras la pantalla tiembla, al mismo ritmo medido en el original. Si la puerta está en otra sala, el juego la enseña con un fundido y luego vuelve. Un detalle curioso del original que se ha respetado: una puerta abierta vuelve a subir cada vez que se entra en su sala.

**Estado al cerrar.** Llaves, piedras y puertas probadas en una Mega Drive real. La lógica del prota sigue dando 996 de 996 pasos idénticos al original.

**Siguiente.** El puzle de la sala 13, que abre el paso a la zona 2.

---

## 2026-12-05 (tarde) — Segunda sesión: la zona 1 entera y un modo para desarrollar

**La zona 1 completa.** Las trece primeras salas del templo ya están en la Mega Drive, conectadas como en el original. Al repasar la navegación de las 55 pantallas se vio que estas trece forman un grupo cerrado: por los bordes no enlazan con el resto, que son otras zonas a las que se llega de otra manera. Así que el siguiente bloque natural es el cambio de zona.

**Los puzles de colores al azar.** Cuatro de esas salas llevan una pieza de color que cambia de una partida a otra. Leyendo el código se vio cómo lo hace el original: al empezar la partida mira el contador de interrupciones (que depende del momento exacto en que el jugador pulsa en el menú) y, con sus dos bits bajos, elige una de cuatro combinaciones fijas guardadas en los datos del juego. Las cuatro se han sacado tal cual de esos datos, y cada sala con puzle se ha preparado en sus cuatro versiones. Comprobación: la combinación que el original deja en memoria al arrancar es una de las cuatro.

Como en la Mega Drive aún no hay menú, la elección se hace en el momento de la primera pulsación del mando, que es lo más parecido a lo que hace el original. Sortearlo nada más encender daría casi siempre el mismo resultado, porque desde el encendido el programa tarda siempre lo mismo.

**Modo desarrollo.** Para recorrer y revisar el mapa sin tener que jugarlo entero, se ha añadido un modo de pruebas que no existe en el original y que no cambia nada mientras está apagado:
- Se activa manteniendo START tres segundos, y en pantalla aparece «DEV» y el número de la sala, con la tipografía del propio juego.
- Abu no muere: lo que normalmente mata (los pinchos) se comporta como suelo o pared.
- START con izquierda o derecha salta a la sala anterior o siguiente.

Al prepararlo se vio un detalle del original: todas las muertes del prota pasan por un único punto (tocar una dureza que mata). La muerte «por caída» que se había visto en las pruebas de la primera sesión eran, en realidad, pinchos al final de la caída.

**Estado al cerrar.** Zona 1 completa y modo desarrollo, los dos probados en una Mega Drive real. La lógica del prota sigue dando 996 de 996 pasos idénticos al original.

**Siguiente.** El cambio de zona para llegar al resto del templo (y las dos salas con piezas a medio tile), luego objetos y enemigos.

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
