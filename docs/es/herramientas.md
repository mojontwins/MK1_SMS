# Las herramientas

Todo lo que hay en `tools/`, para qué sirve y cómo se le habla. La mayoría no las llamarás nunca a mano: lo hace `build.bat`. Pero cuando algo se queje, o quieras hacer algo raro, aquí está.

| Para | Herramienta | Entra | Sale |
|---|---|---|---|
| **Mapas y bichos** | [`aportador`](#aportador) | Tus manos | `.apor` |
| | [`apor2sms`](#apor2sms) | `.apor` | `.map`, `.ene`, comportamientos y tamaños |
| | [`rawmapchrrom`](#rawmapchrrom) | `.map` | Mapas para el cartucho |
| | [`eneexp3`](#eneexp3) | `.ene` | Enemigos y hotspots para el cartucho |
| | [`sections`](#sections) | `sections.txt` | Las secciones del scroll |
| | [`pencompiler`](#pencompiler) | Guiones de jefes | `compiled_enems.h` |
| **Gráficos** | [`smsgfx`](#smsgfx) | `.png` y un guion | Tiles, paletas y dibujos |
| **Música y efectos** | [`vgm2psg`](#vgm2psg) | `.vgm` | `.psg` |
| | [`ftxt2vgm`](#ftxt2vgm) | FamiTracker | `.vgm` |
| | [`ftsfx2vgm`](#ftsfx2vgm) | Efectos de FamiTone2 | `.vgm` |
| | [`wyz2vgm`](#wyz2vgm) | WYZTracker | `.vgm` |
| | [`ftxt2dmf`](#ftxt2dmf) | FamiTracker | DefleMask, para editar |
| **Textos** | [`cstr2bin`](#cstr2bin) | Un `.h` con textos | Textos en un banco |
| **El cartucho** | [`agnes_lib`](#agnes_lib) | Todo lo anterior | La ROM |
| **Para portar** | [`cpcmap2sms`](#cpcmap2sms) | Mapas de 15×10 | Mapas de 16×12 |

## Compilarlas

Sólo hay que hacerlo una vez, y otra si cambias alguna o te bajas una versión nueva del repositorio.

```
tools\build_tools.bat          (Windows)
tools/build_tools.sh           (Linux)
```

Hace falta **FreeBASIC** para todas, menos para `apor2sms`, que es C++ y quiere un `g++`. En Windows, `smsgfx` necesita además tres archivos de `libpng`. Los detalles están en la cabecera de los propios `build_tools`. El **Aportador** ya viene compilado para Windows.

En los ejemplos quito el `.exe`. En Windows se llaman `smsgfx.exe`, `vgm2psg.exe`…

## El viaje entero

Cuando haces doble clic en `build.bat`, pasa esto:

1. `smsgfx` convierte los gráficos.
2. `apor2sms` saca del `.apor` el mapa, los bichos y los comportamientos.
3. `rawmapchrrom` y `eneexp3` los preparan para el cartucho. Con `scroll`, `sections` se lee `sections.txt`.
4. `ftxt2vgm`, `ftsfx2vgm` y `vgm2psg`, la música y los efectos.
5. `agnes_lib pack` reparte todo eso en bancos y hace un índice.
6. `zcc`, el compilador, compila el motor y tu código.
7. `agnes_lib rom` lo junta, le pone la cabecera de Sega y tienes un `.sms`.

Todo lo que sale va a `dev/data/` y `dev/assets/`. No lo edites: la próxima vez se machaca.

## Aportador

El editor de mapas, enemigos y comportamientos. Se abre con un doble clic y tiene sus propios capítulos: el [3](./tutorial-cap03.md) para el mapa y el [5](./tutorial-cap05.md) para lo demás. Su manual completo está en [`tools/aportador/README.md`](../../tools/aportador/README.md).

¿Prefieres Mappy y Ponedor? Mira [aquí](./legacy.md).

## apor2sms

Lee un `.apor` y saca lo que le pidas:

```
apor2sms nivel.apor [opciones]
```

| Opción | Qué hace |
|---|---|
| `--info` | Cuenta lo que hay: tamaño, objetos, llaves y recargas |
| `--map F` | Escribe el mapa |
| `--maplist F CERROJO PREFIJO` | Empieza la lista de mapas para `rawmapchrrom`. `CERROJO` es el número del tile de los cerrojos, y `PREFIJO`, el nombre |
| `--mapadd F CERROJO PREFIJO` | Lo mismo, pero añade al final. Para el segundo nivel y los siguientes |
| `--ene F` | Escribe los enemigos y los hotspots |
| `--behs F NOMBRE` | Escribe los comportamientos, en C |
| `--header F PREFIJO` | Escribe los tamaños y las cuentas: `LEVEL0_MAP_W`, `LEVEL0_OBJECTS`… |

Y al revés, hace un `.apor` con archivos sueltos:

```
apor2sms --new nuevo.apor --map-in mapa.map --ene-in bichos.ene --behs-in behs.txt --tileset-in ts.png --size 6 5
```

Con `--fixmappy` le resta 1 a todos los tiles, que es lo que hay que hacer cuando Mappy ha metido uno negro al principio.

**Se queja de:** que el `ts.png` de ahora no es el que lleva dentro el `.apor`. Compila igual, pero dale a *Reimportar el tileset actual* en el Aportador.

## rawmapchrrom

```
rawmapchrrom in=data/maps.txt bin=data/maps.bin out=assets/maps.h maxtile=47
```

| | |
|---|---|
| `in=` | La lista de mapas. Una línea por mapa: `archivo,ancho,alto,cerrojo,prefix=NOMBRE`. La escribe `apor2sms` |
| `bin=` | Cómo se llaman los archivos que salen |
| `out=` | El `.h`, con dónde empieza cada pantalla y la lista de cerrojos |
| `maxtile=` | Avisa si usas un tile más alto. Con un tileset de 48, 47 |

Cada pantalla son 192 bytes, y si hay dos iguales se guarda una. También escribe `maps.bin.lst`, que es lo que incluye `res.lst`.

En la lista caben además `fixmappy` y varios cerrojos separados con guiones (`15-31`).

**Se queja de:** un mapa que no encuentra. En Linux, `level00.map` y `level00.MAP` son distintos.

Sus primos `rle44mapMK1`, `rle44mapchrrom` y `rle53mapchrrom` hacen mapas **comprimidos**, de los de la NES. Ocupan menos, pero sólo admiten 16 o 32 tiles. En la Master System sobra sitio, y no los usa nadie. El último ni siquiera se compila con los demás.

## eneexp3

```
eneexp3 data/level0.ene assets/enems0.h 0 1 gencounter bin
```

Por orden: lo que entra, lo que sale, el número del nivel y cuánto se le suma a la Y, que siempre es 1. Luego:

| | |
|---|---|
| `gencounter` | Cuenta los enemigos que se pueden eliminar, en `KILLABLE_ENEMS_0` |
| `bin` | Los datos, a un `.bin` para el cartucho, y en el `.h` sólo los números |
| `nohotspots` | Sin hotspots |

Cada enemigo ocupa 4 bytes, así que una pantalla son 12, más 2 del hotspot.

## sections

```
sections in=sections.txt maps=data/maps.txt out=assets/sections.h
```

Lee el dibujo de `sections.txt` y comprueba que cada letra sea una línea recta. Está todo en el [capítulo 12](./tutorial-cap12.md). El mapa se busca por el nombre, sin la carpeta: `map level0.map`.

## pencompiler

```
pencompiler guiones.spt assets/compiled_enems.h
```

Convierte las coreografías de los jefes. Las órdenes están en el [capítulo 15](./tutorial-cap15.md#truco-2-un-jefe). El primer `BEGIN` es el guion 0, el segundo el 1, y ese es el número que se pone de atributo en el Aportador. Con `debug` al final, te enseña en qué se convierte cada línea.

**Se queja de:** una orden que no conoce, un número fuera de 1 a 7, y un `RETURN` a una marca que no está o que queda a más de 63 bytes. Cada orden es un byte, y `EXTERN`, dos.

## smsgfx

La que más vas a usar. Se le da un guion y hace todo lo que el guion diga:

```
smsgfx gfx.spt
```

Los nombres de archivo del guion se buscan desde la carpeta en la que estás, por eso `build.bat` entra antes en `gfx`.

Un guion es una lista de órdenes, una por línea. Las coordenadas van en **píxeles** y los tamaños en **caracteres** de 8×8, menos en `METATILES`, que son bloques de 16×16. Con `#` se escribe un comentario.

### Lo básico

| Orden | Qué hace |
|---|---|
| `OPEN archivo.png` | Abre un dibujo. Las órdenes siguientes cortan de él |
| `TRANSPARENT r, g, b` | El color transparente de los sprites |
| `BACKDROP r, g, b` | El color del borde de la pantalla, si no es el transparente |
| `CHARSET nombre, x, y, cols, filas` | Una fuente. Los caracteres van seguidos y no se quitan los repetidos |
| `METATILES nombre, x, y, cols, filas` | El tileset. Escribe la tabla `nombre_tmaps` |
| `SPRITES nombre, x, y, ancho, alto, cols, filas, dx, dy` | Dibujos de ancho×alto caracteres. Salen `nombre_00`, `nombre_01`… `dx, dy` es el punto de agarre, del [capítulo 4](./tutorial-cap04.md) |
| `SPRCHARSET nombre, x, y, cols, filas` | Sprites sueltos de 8×8, seguidos: el marcador, las balas. Define `NOMBRE_FIRST` |
| `SCREEN nombre, x, y, cols, filas, plano.bin` | Un dibujo entero. Con `RLE` al final, comprime el plano |
| `OUTPUT fondo.bin, sprites.bin, cabecera.h` | Adónde va todo. **Siempre la última** |

### Detrás de `SPRITES`

| | |
|---|---|
| `FLIPPED` | Hace también el espejo. Los nombres acaban en `_a` (como está) y `_b` (al revés) |
| `STREAM` | Por goteo: sólo ocupa el sitio de un dibujo. [Capítulo 15](./tutorial-cap15.md#truco-3-el-protagonista-por-goteo) |
| `BASE n` | Empieza a numerar por n. Para seguir una serie que empieza en otro sitio |

### Colores

| Orden | Qué hace |
|---|---|
| `SPRPAL r,g,b r,g,b …` | Los colores de los sprites, del 1 en adelante, en este orden |
| `BGPAL r,g,b r,g,b …` | Los del fondo, desde el 0. Para que dos tilesets tengan los de la fuente en el mismo sitio |
| `BGEFFECT r,g,b …` | Los que vas a cambiar durante el güego. Van justo detrás de los de `BGPAL` |
| `PALVARIANT nombre, cambios.png` | Otra paleta: fila 0, los colores de siempre, y fila 1, en qué se convierten. Salen `sms_pal_bg_nombre` y `sms_pal_spr_nombre` |

Si no pones `SPRPAL` ni `BGPAL`, el orden lo decide él, y puede cambiar si cambias los dibujos.

### Para güegos gordos

| Orden | Qué hace |
|---|---|
| `PREFIX nombre` | Las paletas se llaman `nombre_pal_bg`, para tener varios guiones |
| `BGBASE n` | El fondo empieza en el tile n. Con los sprites en los 256 primeros, `BGBASE 256` |
| `BGSKIP n` | No escribe los n primeros tiles, porque ya los carga otro. Para compartir la fuente |
| `TMAPSOUT archivo.bin` | La tabla de metatiles, a un banco |
| `SPRSET nombre, archivo.bin` | De aquí en adelante, los sprites son de un juego aparte. Define `NOMBRE_SPR_FIRST`. Para que cada nivel cargue los suyos |
| `STREAMOUT archivo.bin` | Adónde van los dibujos `STREAM` |
| `PRIORITY nombre, n, n-m, …` | Esos metatiles se pintan **por delante** de los sprites. Para pasar por detrás de una columna. El jugador también se esconde |
| `NAMES HEX` | Numera en hexadecimal: `_0A`. Costumbres de la NES |

Los guiones de Cheril, en `games/02_cheril_the_writer/gfx/`, lo usan casi todo.

### Lo que hace sin que se lo pidas

* Redondea los colores a los 64 de la consola.
* Guarda una sola vez los trozos de fondo repetidos, aunque estén del revés. Con los sprites, sólo si son idénticos.
* Si un trozo de fondo cabe en la paleta de los sprites, usa ésa, y te ahorras colores.
* Si sobran colores, junta los menos usados con el más parecido, y te lo dice.

### Cuando se queja

| Dice | Es que |
|---|---|
| `background palette full` | Hay más de 16 colores en el fondo. Te dice cuál ha cambiado por cuál |
| `background tiles past 447` | Demasiados trozos distintos |
| `only 192 fit from tile 256` | Demasiados sprites. Quita espejos, usa `STREAM` o haz juegos con `SPRSET` |
| `no free byte value for the RLE tag` | El dibujo es demasiado variado para comprimirlo. Quita `RLE` |
| `BGEFFECT colour … is not in the pictures` | Ese color no está en los dibujos. Mira si lo has escrito bien |

## vgm2psg

```
vgm2psg cancion.vgm cancion.psg -q
vgm2psg salto.vgm salto.psg -sfx 23 -q
```

Cualquier `.vgm` o `.vgz` del chip de la Master System, venga de DefleMask, de Furnace o de las herramientas de abajo.

| | |
|---|---|
| `-sfx 23` | Es un efecto: quédate sólo con el canal 2 y el ruido, que son los de los efectos |
| `-rate 50` o `60` | A cuántos cuadros por segundo está escrita. Lo suele saber solo |
| `-q` | Callado |
| `-raw`, `-nocomp`, `-compat` | Para otros reproductores. Con el nuestro **no** valen |

El primer byte del `.psg` dice si la canción es de 50 o de 60 cuadros, y con eso suena a la misma velocidad en todas las consolas.

## ftxt2vgm

```
ftxt2vgm music.txt data/mus.vgm -all
```

Coge lo que saca FamiTracker con *File > Export text* y lo toca para el chip de Sega.

| | |
|---|---|
| `-all` | Todas las canciones: `mus_00.vgm`, `mus_01.vgm`… |
| `-t N` | Sólo la N |
| `-list` | Las enseña y ya está |
| `-map ABCD` | A qué canal va cada uno de los cuatro. De serie, `0123`. Con `-`, se calla |
| `-sfx` | Sin bucle |
| `-trivol N` | Volumen del triángulo: 0 es el más fuerte, y 15, nada |
| `-periodic` | El ruido corto de la NES, con el ruido periódico de Sega |

El `.vgm` se puede escuchar en cualquier reproductor, sin compilar el güego. Lo que se pierde por el camino está contado en el [capítulo 8](./tutorial-cap08.md).

## ftsfx2vgm

```
ftsfx2vgm sounds.s data/fx.vgm
```

Los efectos de un güego de AGNES en la NES, tal cual, uno por archivo. Con `-n 3` hace sólo el 3, y con `-list` los enseña. Luego, `vgm2psg … -sfx 23`.

## wyz2vgm

```
wyz2vgm player.bin cancion.mus cancion.vgm
wyz2vgm player.bin -sfx 4 fx.vgm
```

Canciones y efectos de **WYZTracker**, de los güegos de Amstrad. No los traduce: ejecuta el reproductor de verdad en un Z80 de mentira y apunta lo que suena. `player.bin` se monta con los instrumentos del güego, y el ejemplo está en `games/01_sgt_helmet/mus/wyz_wrap.asm`.

## ftxt2dmf

```
ftxt2dmf music.txt cancion.dmf -t 0
```

Ésta es para tu músico. Pasa una canción de FamiTracker a un módulo de **DefleMask** de Master System, con sus patrones y sus instrumentos, para que la arregle a mano y la exporte a `.vgm`. También se abre en Furnace.

## cstr2bin

```
cstr2bin textos.h data/textos.bin assets/textos.h LIB_TEXTOS_ADDR
```

Saca los textos de un `.h` y los manda a un banco. Los textos tienen que estar escritos así:

```c
const unsigned char hola [] = "HOLA, LALA!";
```

Con `-D SPANISH` al final elige una rama de los `#ifdef`. Así se hacen dos idiomas con el mismo archivo. Cómo se usan después, en el [capítulo 14](./tutorial-cap14.md#mudanza-número-2-los-textos).

## agnes_lib

El bibliotecario. Trabaja dos veces.

### `pack`: repartir

```
agnes_lib pack res.lst assets/res
```

Lee `res.lst` y mete cada cosa en un banco, las grandes primero. Deja:

| | |
|---|---|
| `assets/res.h` | Los `LIB_…` |
| `assets/res_index.asm` | El índice que usa el güego |
| `assets/res_BANK_02.bin`… | Los bancos |
| `assets/res_report.txt` | Qué hay en cada banco y cuánto queda |

En `res.lst`, cada línea es un recurso: nombre, archivo y, si quieres, opciones.

| | |
|---|---|
| `nombre archivo.bin` | Un recurso. Como mucho, 16 KB |
| `… group=sfx` | Todos los del mismo grupo van juntos, en el mismo banco |
| `… bank=5` | En ese banco, y no hay más que hablar |
| `… align=256` | Que empiece en un múltiplo de 256 |
| `@rom 128` | Tamaño del cartucho: 128, 256 o 512 |
| `@codebank 2 4096` | Los primeros 4.096 bytes del banco 2 son para código |
| `@firstbank 3` | No uses los bancos anteriores al 3 |
| `@include archivo.lst` | Mete otra lista. La de los mapas la escribe `rawmapchrrom` |

Los efectos van **los primeros** y en orden, porque el motor los llama por su número.

### `rom`: montar

```
agnes_lib rom lala.tmp assets/res lala.sms kb=128
```

Junta el código con los bancos, hace la cabecera y te cuenta cómo vas:

```
agnes_lib: fixed banks 0-1: 13647 / 32752 bytes used, 19105 free
agnes_lib: RAM: 1483 / 8176 bytes used, 6693 free (for the stack too)
```

`kb=` tiene que coincidir con `@rom`. Con `region=` se cambia el código de país de la cabecera, que de serie es 4, *Export*.

### Cuando se queja

| Dice | Es que |
|---|---|
| `the fixed banks are full` | No cabe el código. [Capítulo 14](./tutorial-cap14.md) |
| `bytes of code, but @codebank reserves` | La reserva del banco 2 se ha quedado corta. Súbela |
| `bank 2 has code … and data` | Has encendido `CODE_BANK` y no has puesto `@codebank` en `res.lst` |
| Que un archivo no está | Mira si el nombre de `res.lst` es el mismo que escribe la herramienta anterior |

## cpcmap2sms

```
cpcmap2sms entra.map sale.map 1 24 -ene entra.ene sale.ene
```

Convierte las pantallas de 15×10 de los güegos de Spectrum y Amstrad a las de 16×12 de aquí. Repite la fila de arriba, la de abajo y una columna, que busca donde menos se note. Los bichos se mueven a la vez. Así se portó Sgt. Helmet.

| | |
|---|---|
| `-pair a b` | Esos dos tiles son un dibujo: no metas nada en medio |
| `-prefer C` | La columna que se prefiere repetir. De serie, la 12 |
| `-cols archivo.txt` | O la dices tú, sala a sala |
| `-base0` | Escribe los tiles contando desde 0, como los quiere el Aportador |

Luego siempre hay que repasar el mapa a mano, porque una máquina no sabe dónde queda fea una columna.

## Hacer las cosas sueltas

¿Quieres escuchar una canción sin compilar todo? ¿Ver si el tileset cabe? Abre una consola en `dev` y llama a una sola:

```
..\..\..\tools\vgm2psg.exe data\mus_00.vgm data\prueba.psg
```

Si la llamas sin nada detrás, casi todas te cuentan cómo se usan.

[Índice](./README.md) · [La API](./api.md) · [`config.h`](./config.md) · [Los ganchos](./ganchos.md)
