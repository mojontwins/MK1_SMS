# Aportador

> Esta es una copia. El original se desarrolla en MK1v3.100 y en Churrera, y
> `UPSTREAM_COMMIT` dice de qué versión salió. `src/` está sin cambios: si
> hay que tocar algo, tócalo allí y vuelve a copiar aquí `src/`,
> `CMakeLists.txt` y `aportador.exe`. `tools/apor2sms` usa `project`, `json` y
> `base64` de este `src/`, así que después hay que compilar las utilidades.
>
> En **MK1_SMS** las pantallas son de 16 x 12, y no hace falta exportar:
> `apor2sms` lee el `.apor` directamente. Está contado en el
> [tutorial](../../docs/es/tutorial-cap03.md).

Editor de mapas, enemigos y hotspots para MK1: lo que hacían Mappy y
`ponedor` juntos, en un solo programa. Guarda todo (mapa, tilesets,
enemigos, hotspots, comportamientos y adónde se exporta cada cosa) en un
fichero `.apor`, y exporta el `.map` y el `.ene` de siempre con un botón.


## Arrancar

En Windows, `tools\aportador\aportador.exe` (no necesita nada más). Se le puede
pasar un proyecto: `aportador.exe juego.apor`.

## Pasar un mapa de Mappy

**Archivo > Nuevo desde un mapa de Mappy (.fmp)** hace un proyecto con el
mapa de un `.fmp` y sus gráficos como tileset (se le dice el tamaño de la
pantalla: 15 x 10 en MK1). **Archivo > Importar > Mapa de Mappy (.fmp)** lo
mete en el proyecto que hay abierto (cambia el tamaño del mapa si hace
falta). Se leen los mismos números que exporta Mappy en el `.map`.

Si Mappy metió un tile negro al principio (porque el primer tile del PNG no
era negro), hay que marcar **Restar 1 a los tiles**: es lo que hacía
`fixmappy`. Si el proyecto ya tiene el tileset de verdad, Aportador lo mira
solo y lo propone (compara los gráficos del FMP con los del tileset).
Después, importa el PNG de verdad (**Archivo > Importar > Tileset**) y
quita el del FMP si sobra.

Cada cosa se puede importar por separado en **Archivo > Importar**: el
tileset (`.png`), el mapa (`.fmp` o `.map`), los enemigos y hotspots
(`.ene`) y los comportamientos (`behs.txt` o `config.h`).

Para pasar un juego entero: **Nuevo desde un mapa de Mappy** con su `.fmp`,
importar su PNG (y, si hace falta, quitar el tileset del FMP), su `.ene` y
sus comportamientos, comprobar los bordes y guardar el `.apor`. Al exportar
por primera vez, elegir el `.map`, el `.ene` y el `behs.txt` de siempre; a
partir de ahí, un clic. Si se restó 1, quitar `fixmappy` de `buildlevel`.

## Proyecto nuevo

**Archivo > Nuevo**: el tamaño del tile (pixels), de la pantalla (tiles) y
del mapa (pantallas), y cuántos enemigos hay por pantalla. Por defecto, los
de MK1: tiles de 16 x 16, pantallas de 15 x 10 y 3 enemigos. El tamaño del
mapa se puede cambiar luego en **Mapa > Propiedades**.

**Archivo > Importar tileset**: un PNG. Los tiles se cuentan por filas, de
izquierda a derecha y de arriba abajo, desde el 0, tal cual: no se añade un
tile negro al principio como hace Mappy. Como mucho 256 tiles.

* **Pixels el doble de anchos**: para los tilesets de CPC en modo 0, que
  están a la mitad de ancho. Se ven al doble, como en la máquina.
* Se pueden importar varios tilesets equivalentes (ZX, CPC, GB...) y cambiar
  de uno a otro en la barra (**Tileset**).
* El PNG se guarda dentro del proyecto. Si cambia, **Archivo > Reimportar el
  tileset actual** lo vuelve a leer.

## Editar el mapa

| | |
|---|---|
| Botón izquierdo | Pintar con el tile actual (se puede arrastrar). |
| Botón derecho | Borrar: pone el tile 0 (se puede arrastrar). |
| ALT + botón izquierdo | Coger el tile que hay debajo. |
| Botón central (o ESPACIO + izquierdo) | Arrastrar la vista. |
| Rueda | Mover la vista arriba y abajo (con MAYÚSCULAS, a los lados). |
| CTRL + rueda | Zoom (en el mapa o en la paleta, donde esté el ratón). |
| Cursores | Saltar de pantalla en pantalla. |
| TAB (o F2 y F3) | Modo mapa o modo ponedor. |
| E | Enemigos y hotspots también en modo mapa. |
| B | Comportamientos de los tiles. |
| G | Rejilla de tiles. |
| N | Números de pantalla. |
| 1 a 4 | Zoom del mapa. MAYÚSCULAS + 1 a 4, zoom de la paleta. |

### Seleccionar, copiar y pegar

| | |
|---|---|
| MAYÚSCULAS + arrastrar | Selecciona un rectángulo (quita la selección que hubiera). |
| CTRL + clic (o arrastrar) | Añade o quita casillas sueltas: la primera dice si se añaden o se quitan. |
| CTRL + C / CTRL + X | Copia / corta la selección (al cortar, las casillas se quedan con el tile 0). |
| CTRL + V | Pega: lo copiado sigue al ratón; cada clic pega (las veces que haga falta). Botón derecho o ESC terminan. |
| CTRL + A / CTRL + D, ESC | Selecciona todo / quita la selección. |
| CTRL + F | Rellena la selección con el tile actual. |
| CTRL + R | Reemplaza un tile por otro. |
| CTRL + W | Intercambia dos tiles. |
| CTRL + Z / CTRL + Y | Deshace / rehace (pintar, pegar, reemplazar, enemigos, hotspots, cambios de tamaño...). |

Lo seleccionado se ve rayado en azul. Una selección que no es un
rectángulo (con huecos, o casillas sueltas) se pega igual: **las casillas
que no estaban seleccionadas no se pegan**, y debajo se queda lo que había.
Reemplazar e intercambiar actúan en la selección si la hay, y si no, en
todo el mapa.

Las líneas amarillas son los límites de las pantallas; en la esquina de
cada una, su número. La paleta tiene su propio zoom, y los tiles van
separados para que se distingan bien.

**El HUD** (la barra de abajo) dice, para el tile que hay bajo el ratón:
la pantalla (número y coordenadas en el mapa), el tile dentro de la
pantalla, su posición en pixels dentro de la pantalla (la que usa el motor),
el número de tile y sus coordenadas en el mapa entero.

## Modo ponedor: enemigos y hotspots

Hay dos modos, en la barra (**Mapa** y **Ponedor**; F2 y F3, o TAB para
cambiar). En modo ponedor el mapa no se pinta: los clics ponen enemigos y
hotspots, como en `ponedor`:

| | |
|---|---|
| Clic izquierdo en una casilla vacía | Enemigo nuevo: pide el tipo; luego, un clic en el final de la trayectoria (en la misma pantalla; una línea sigue al ratón) y pide `n`, `s1` y `s2`. ESC o el botón derecho cancelan. |
| Clic izquierdo en el principio (cuadrado) o el final (círculo) | Edita el enemigo: todos sus valores, o **Borrar**. |
| Arrastrar el principio o el final | Mueve ese extremo. |
| Clic derecho | El hotspot de la pantalla: su tipo (0 lo quita). Solo hay uno por pantalla. |
| Arrastrar el hotspot | Lo mueve a otra casilla. |

Los números (tipo, `n`, `s1`, `s2`) van en hexadecimal, como en `ponedor`.
En el cuadrado del principio va el tipo, y en el círculo del final, `n` (en
MK1, la velocidad). Los hotspots se dibujan con su tile de verdad (el 16 +
tipo; el tipo 3, con el 16) y el número en la esquina.

Cada pantalla tiene sus huecos de enemigos (3 en MK1; se cambian en **Mapa >
Propiedades**). Un enemigo nuevo va al primer hueco libre, como en
`ponedor`; el orden importa, porque el motor y los scripts los cuentan por
su hueco. El HUD dice cuántos hay en la pantalla y qué hay bajo el ratón.

**Ver > Enemigos y hotspots en modo mapa** (E) los enseña también mientras
se edita el mapa.

**Archivo > Importar enemigos y hotspots (.ene)** lee un `.ene` de
`ponedor` (los hotspots de 2 o 3 bytes se detectan solos).

## Comportamientos y comprobador de bordes

Cada tile tiene su comportamiento (los bits de MK1: 1 mata, 2 esconde, 4
plataforma, 8 obstáculo, 16 rompible; 10 son las cajas y los cerrojos):

* **Clic derecho en la paleta**: el comportamiento de ese tile, bit a bit.
* **Mapa > Importar comportamientos**: un `behs.txt` (números separados por
  comas) o el `config.h` de MK1 (la tabla `comportamiento_tiles`).
* **Ver > Comportamientos** (B): el número de cada tile en su esquina, en el
  mapa y en la paleta (en rojo los obstáculos, en magenta los que matan, en
  verde las plataformas...).

**Mapa > Comprobar bordes de pantalla** (CTRL + B): mira cada borde entre
dos pantallas. Al cambiar de pantalla, el jugador pasa de la columna 14 a la
0 (o de la fila 9 a la 0, o al revés); si en un lado hay un obstáculo y en
el otro no, se puede quedar atascado: es un **error**. En los bordes del
mapa, un tile que no es obstáculo deja salir del mapa: es un **aviso**
(porque a veces se hace a propósito). Un clic en una línea lleva a ese
sitio, con las casillas marcadas en rojo.

## Exportar

**Exportar** (o CTRL + E) exporta el mapa (`.map`), los enemigos y
hotspots (`.ene`) y, si se han definido, los comportamientos (`behs.txt`,
tantos como tiles tenga el tileset y al menos los 48 que lee `buildlevel`). La primera vez pregunta dónde va cada uno; después
exporta siempre al mismo sitio sin preguntar (se guarda en el proyecto, con
la ruta relativa a él). En el menú **Archivo** están también por separado,
y con **como...** se vuelve a preguntar.

* El `.map` es el de Mappy: un byte por tile, fila a fila de todo el mapa.
  Como Aportador no desplaza los tiles, **no hace falta `fixmappy`** en
  `buildlevel`.
* El `.ene` es el de `ponedor`, con hotspots de 3 bytes (`x, y, tipo`) o,
  para versiones viejas del motor, de 2 (`xy, tipo`; `buildlevel ... 2bytes`
  y `ene2h ... 2bytes`). Se elige en **Mapa > Propiedades**. En la cabecera
  van el `.map` y el PNG, para que `ponedor` lo pueda abrir.

## El fichero `.apor`

Es JSON, y se puede leer a ojo: cada fila del mapa va en una línea. Los PNG
van dentro, en base64.

## El mapa de otro proyecto (`map_from`)

Para niveles con el mismo mapa y distintos enemigos: **Mapa > Usar el mapa
de otro proyecto...** hace que el mapa (y los comportamientos, los tilesets
y los strips) sea el de otro `.apor`, que se apunta relativo a este
(`"map_from": "../level2/map.apor"`). Este guarda solo sus enemigos y
hotspots; lo que se pinta se guarda en el otro, así que hay una sola copia
del mapa. El título de la ventana lo dice. **Copiar aquí el mapa
compartido** vuelve a tener una copia propia. El otro `.apor` no puede usar
a su vez el de un tercero.

## Compilar

No suele hacer falta: `aportador.exe` ya viene en esta carpeta. Para
compilarlo a mano:

* **Windows**: con [MSYS2](https://www.msys2.org) (ver `build.bat`).
* **Linux**: `./build.sh` (ver las dependencias en el propio script). Deja
  el ejecutable en `tools/aportador/aportador`.

Solo usa [FLTK](https://www.fltk.org) 1.4, que se descarga y se enlaza
estático la primera vez que se compila.

## Lo que no hace

* Capas: hay una sola (como en MK1).
* Los tipos de enemigo son números, como en `ponedor`: lo que significan
  depende del motor.
* El comprobador solo mira si en los bordes hay obstáculo en un lado y no en
  el otro; lo demás (saltos, plataformas) depende de cómo esté configurado
  el juego.

## Subtilesets (MK1v6)

Para los juegos de MK1v6 con `ENABLE_SUBTILESETS`: los tiles 16-31 de
cada pantalla salen de un **strip** de 16 tiles que elige la pantalla, así
que un nivel puede usar muchos más de 48 tiles distintos.

Se activa en **Mapa > Propiedades > Subtilesets**. El tileset es el de
siempre, con 48 tiles: el 0-15 (strip 0 del nivel), el 16-31 (puede ir
vacío) y el 32-47 (el strip de objetos). Los strips intercambiables son
una **lista de PNG aparte**, de 16 tiles cada uno (por ejemplo, 256 x 16
pixels), cada uno con sus 16 comportamientos:

* **Mapa > Strips > Añadir strip (PNG)...** añade un PNG a la lista (16
  como mucho). Si junto al PNG hay un `.beh` con el mismo nombre
  (`w0r1.png` → `w0r1.beh`), se cargan sus comportamientos.
* **Reimportar un strip...** lo vuelve a leer (después de retocar el PNG);
  **Quitar un strip...** lo quita (las pantallas que lo usaban se quedan
  sin strip y los de detrás bajan un número).
* En la paleta, debajo de los tiles del tileset, sale cada strip con su
  nombre. Clic derecho sobre uno de sus tiles cambia su comportamiento (el
  del strip, no el del tileset).
* El mapa solo guarda tiles de 0 a 31. Los tiles 16-31 de una pantalla se
  ven (y se comportan) como los del strip de esa pantalla.
* Al pintar con un tile de un strip, la pantalla se queda con ese strip y
  en el mapa se guarda su tile 16-31. Si la pantalla ya usa otro strip, no
  se pinta (lo dice el HUD). Rellenar, cambiar e intercambiar usan el
  número de mapa del tile (16-31).
* Los tiles 32-47 no se pintan: son el strip de objetos.
* **Mapa > Strip de una pantalla** (S) cambia o quita el strip de la
  pantalla que hay bajo el ratón. El HUD dice el strip de cada pantalla.
* **Mapa > Exportar los strips por pantalla (.sts)** escribe el strip de
  cada pantalla (-1 = ninguno) para `mklevel` (`sts=`). **Mapa > Strips >
  Exportar comportamientos de los strips (.beh)** escribe un `.beh` (16
  números separados por comas) junto al PNG de cada strip. **Exportar
  todo** escribe las dos cosas.
* Antes de exportar se comprueba que el mapa solo tenga tiles de 0 a 31,
  que cada pantalla que usa tiles 16-31 tenga strip y que el strip exista.
  Si algo falla, no se exporta nada.

Con la herramienta `strip` de MK1v6, cada PNG de la lista se convierte con
su `.beh`: `strip in=w0r1.png behsfile=w0r1.beh out=w0r1.bin`. El strip 0
y el de objetos salen del tileset: `first=0` y `first=32` con
`behsfile=behs.txt`. El orden de la lista es el de `strips=` en el archivo
de nivel. Desde la línea de órdenes:
`aportador juego.apor --export-sts juego.sts`.
