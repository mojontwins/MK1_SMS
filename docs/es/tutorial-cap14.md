# Capítulo 14: Bancos y memoria

## Ya no cabe

Este capítulo empieza el día en que compilas y sale esto:

```
agnes_lib: ERROR: the fixed banks are full: 33647 bytes, and only 32752 fit (895 too many). Move code or data to a bank
```

El cartucho es de 128 KB, llevas gastados 50, y te dice que **no cabe**. ¿Será posible?

Es posible. Un cartucho de Master System no es un cajón, es **un armario con varios cajones**, y has llenado uno. Vamos a ver cuáles son, cómo se mira lo que queda en cada uno y cómo se pasan las cosas de unos a otros. De paso, nuestro castillo va a estrenar dos lujos: un nivel con **su propio tileset** y un **portadón** de pantalla completa.

![El portadón y los dos niveles](./img/14_lujos.png)

## El armario

![Los cuatro sitios](./img/14_armario.png)

Hay cuatro sitios, y ninguno sirve para lo del otro:

| Sitio | Cuánto mide | Qué vive ahí |
|---|---|---|
| **Bancos fijos** (0 y 1) | 32 KB | El motor, tu código y las tablas de los `.h`. Siempre están a la vista |
| **Bancos de datos** (2 en adelante) | 16 KB cada uno | Gráficos, mapas, enemigos, música, efectos. **Sólo se ve uno cada vez** |
| **RAM** | 8 KB | Las variables |
| **VRAM** | 16 KB | Los tiles que se pueden dibujar ahora mismo |

El procesador de la consola sólo llega a ver 64 KB, y por eso hay trampa. Los 32 KB fijos están siempre ahí. Los demás bancos se turnan detrás de una **ventana** de 16 KB: pides el 5 y por la ventana se ve el 5. Pides el 3 y el 5 desaparece.

Cuando compilas, `agnes_lib` te dice cómo vas:

```
agnes_lib: fixed banks 0-1: 13647 / 32752 bytes used, 19105 free
agnes_lib: RAM: 1483 / 8176 bytes used, 6693 free (for the stack too)
```

Eso es la plantilla. Para que te hagas una idea, así van los güegos del repositorio:

| Güego | Fijos libres | RAM libre | Cartucho |
|---|---|---|---|
| La plantilla | 19.105 | 6.693 | 128 KB |
| **Sgt. Helmet** | 9.036 | 6.016 | 128 KB |
| **Cheril the Writer** | 11.489 | 4.912 | 128 KB |
| **Espitene** | 2.683 | 3.845 | 256 KB |

De la RAM deja siempre **medio KB libre** como poco. Ahí también vive la pila, que es donde el procesador apunta por dónde iba. Si la pila y tus variables se encuentran, el güego hace cosas paranormales.

Los bancos de datos tienen su informe en `dev/assets/res_report.txt`, banco a banco y con cada cosa y lo que ocupa. Ábrelo. Es como mirar dentro de la nevera.

## Mudanza número 1: el código

El motor tiene bastante código que sólo se usa **al empezar un nivel o al entrar en una pantalla**. No hace falta tenerlo siempre a la vista. Con una directiva se va al banco 2:

```c
#define CODE_BANK				2
```

Ponla en `config.h`, al final de la sección **I**. Y en `dev/res.lst`, debajo de `@rom 128`, resérvale sitio:

```
@codebank 2 4096
```

Eso significa «los primeros 4.096 bytes del banco 2 no son tuyos, que ahí va código». El resto del banco se sigue usando para datos. Compila:

```
agnes_lib: fixed banks 0-1: 12172 / 32752 bytes used, 20580 free
agnes_lib: bank 2: 1567 bytes of code (4096 reserved)
```

Kilo y medio que se ha ido. En la plantilla es poco, porque casi todo lo del motor está apagado. En Cheril son más de 4 KB.

Si te quedas corto con la reserva, `agnes_lib` te lo dice y no hace el cartucho. Y si te pasas, estás desperdiciando sitio. Ajústala al final.

### Y tu código también

Puedes mandar ahí tus propias funciones. Las pantallas de `dev/my/pres.h` son las candidatas perfectas: ocupan mucho y sólo salen cuando no se está jugando. Se marca así, con una línea antes, `BANKED` en la función y otra línea después:

```c
#include "engine/bank_code.h"

void pres (unsigned char what) BANKED {
	// …lo que ya había
}

#include "engine/bank_fixed.h"
```

Para llamarla no cambia nada: `pres (PRES_TITLE)`, como siempre.

Hay tres normas. Son pocas, pero saltárselas no da un error, da un cuelgue:

1. **Desde un banco de código no se ve un banco de datos**, porque comparten ventana. Usa las funciones que van y vuelven solas: `lib_vram`, `lib_copy`, `lib_unrle_vram` y `bank_copy`. Nunca `bankswitch` ni `lib_map`.
2. **Nada que se ejecute en cada cuadro.** Cada llamada cuesta un poco. Para una pantalla de título da igual, y para mover veinte balas no.
3. **No marques funciones que declare el motor** en `agnes/engine/prototypes.h`, como `do_extern_action`. El motor las llamaría como si fuesen normales y saltaría al vacío.

## Mudanza número 2: los textos

Los textos ocupan mucho más de lo que parece. Una letra, un byte. Cheril habla por los codos, y tiene casi 3 KB de charla.

`cstr2bin` coge un `.h` lleno de textos y lo parte en dos: los textos, a un `.bin` para los bancos, y un `.h` nuevo que dice dónde está cada uno. En Cheril es esta línea de `build.bat`:

```
%T%\cstr2bin.exe ..\texts\custom_texts.h data\texts.bin assets\custom_texts.h LIB_TEXTS_ADDR
```

con esta en `res.lst`:

```
texts       data/texts.bin
```

y esta en `config.h`, que se lo cuenta a las cajas de texto del capítulo 7:

```c
#define TEXTS_BANK				LIB_TEXTS_BANK
```

Si eres tú quien quiere imprimir uno, primero hay que traérselo a la RAM:

```c
bank_copy (TEXTS_BANK, mi_texto, mi_buffer, 32);
pr_str (mi_buffer);
```

Para un güego con cuatro frases no merece la pena. Para una aventura, sí.

## Un tileset para cada nivel

En el capítulo 11 los dos niveles compartían los 48 tiles. Ahora Lala se va de excursión a las **ruinas de Cheril**, que tienen los suyos.

En la VRAM caben 448 tiles de 8×8 y ya está. No se puede tener todo dentro a la vez, así que cada nivel **carga lo suyo al empezar**. Eso es `LEVEL_GFX_SETS`.

Parte de una copia nueva de la plantilla en `games/ruinas`. En [`docs/es/ejemplos/cap14`](./ejemplos/cap14) están los archivos:

| Archivo | Cópialo en | Qué es |
|---|---|---|
| `ts1.png` y `ts1.spt` | `gfx/` | El tileset de las ruinas y su guion |
| `ruinas.apor` | `map/level1.apor` | El segundo mapa, de 3×1 pantallas |
| `portada.png` y `portada.spt` | `gfx/` | El portadón, para luego |

### Otro guion de `smsgfx`

Un guion hace un paquete de tiles con su paleta. Dos tilesets, dos guiones. El nuevo es este:

```
PREFIX ts1
TRANSPARENT 255, 0, 255
BACKDROP 0, 0, 0

BGPAL 0,0,0  0,67,88  0,88,248  107,136,255

OPEN font.png
CHARSET font1, 0, 0, 32, 2

OPEN ts1.png
METATILES ts1, 0, 0, 16, 3

OUTPUT ../dev/assets/ts1_tiles.bin, ../dev/assets/nada.bin, ../dev/assets/gfx_ts1.h
```

Dos cosas que no habías visto:

* `PREFIX ts1` hace que la paleta se llame `ts1_pal_bg` en vez de `sms_pal_bg`, para que no se peleen.
* `BGPAL` dice qué colores van los primeros y en qué orden. Son los de la **fuente**. Así, la fuente usa siempre las casillas 0 a 3 y los textos salen bien lleve la paleta que lleve.

Para que el truco funcione, la otra paleta tiene que cumplir lo mismo. Pon esa misma línea en `gfx/gfx.spt`, debajo de `BACKDROP`:

```
BGPAL 0,0,0  0,67,88  0,88,248  107,136,255
```

La fuente va repetida en los dos paquetes. Son 2 KB tirados, pero a cambio es fácil. Cheril la tiene aparte y se los ahorra: mira `font.spt` y `BGSKIP` en [`games/02_cheril_the_writer/gfx`](../../games/02_cheril_the_writer/gfx).

### Las aduanas

Las mismas cuatro del capítulo 11, con los tiles de más.

**`build.bat`.** Donde se convierte `gfx.spt`, añade los otros dos guiones:

```
..\dev\%T%\smsgfx.exe gfx.spt || exit /b 1
..\dev\%T%\smsgfx.exe ts1.spt || exit /b 1
..\dev\%T%\smsgfx.exe portada.spt || exit /b 1
```

En `build.sh` es:

```
( cd ../gfx && "$T/smsgfx" gfx.spt && "$T/smsgfx" ts1.spt && "$T/smsgfx" portada.spt )
```

El segundo mapa y sus enemigos, igual que en [«Dos en uno»](./tutorial-cap11.md#dos-en-uno).

**`res.lst`.** Enemigos, tiles y portada:

```
enems_1     data/enems1.bin     group=levels
ts1_tiles   assets/ts1_tiles.bin
portada_tiles  assets/portada_tiles.bin
portada_nt     assets/portada_nt.bin
```

**`game.c`**, cada cosa debajo de su hermana:

```c
#include "assets/gfx_ts1.h"
#include "assets/gfx_portada.h"
```

```c
#include "assets/behs1.h"
#include "assets/enems1.h"
```

**`config.h`.** Los tamaños del segundo mapa, antes de `level0.h`:

```c
#include "assets/level1.h"
```

y esto:

```c
#define MAX_LEVELS				2
```

```c
#define LEVEL_GFX_SETS
#define LEVEL_BG_VRAM			0x0000
#define LEVEL_SPR_VRAM			0x2000
```

Los dos números son **en qué sitio de la VRAM** se carga cada cosa: el fondo, desde el tile 0, y los sprites, desde el 256. Son los mismos que usa `game.c` al arrancar. Cada tile ocupa 32 bytes, que en hexadecimal es `0x20`. El tile 64 estaría en `0x0800`.

**`levelset.h`.** La segunda columna de todo, como ya sabes, pero ahora con dos listas nuevas:

```c
// Tiles de fondo y sprites de cada nivel (LEVEL_GFX_SETS)
const unsigned char l_bg_tiles [] = 			{ LIB_BG_TILES, LIB_TS1_TILES };
const unsigned char l_spr_set [] = 				{ LIB_SPR_TILES, LIB_SPR_TILES };
```

Los sprites son los mismos en los dos. Si tus niveles tienen bichos distintos, aquí es donde se cambia. Y las demás quedan así:

```c
const unsigned char * const l_names [] = 		{ "EL CASTILLO", "LAS RUINAS" };

const unsigned char l_scr_ini [] = 			{ 24, 0 };
const unsigned char l_ini_x [] = 			{ 2, 3 };
const unsigned char l_ini_y [] = 			{ 4, 11 };

const unsigned char l_map_w [] = 				{ LEVEL0_MAP_W, LEVEL1_MAP_W };
const unsigned char l_map_h [] =				{ LEVEL0_MAP_H, LEVEL1_MAP_H };

const unsigned char l_player_max_objects [] =	{ 24, 3 };
const unsigned char l_player_max_enems [] = 	{ KILLABLE_ENEMS_0, KILLABLE_ENEMS_1 };

const unsigned char * const l_pal_bg [] = 		{ sms_pal_bg, ts1_pal_bg };
const unsigned char * const l_pal_fg [] = 		{ sms_pal_spr, sms_pal_spr };

const unsigned char * const l_ts_tmaps [] = 	{ ts0_tmaps, ts1_tmaps };
const unsigned char * const l_ts_pals [] = 		{ 0, 0 };
const unsigned char * const l_behs [] = 		{ behs0, behs1 };
const unsigned char * const * const l_spr_enems [] = { spr_enems0, spr_enems0 };

const unsigned char l_map_chr_rom_bank [] = 	{ MAP_00_CHRROM, MAP_01_CHRROM };
const unsigned int * const l_map [] = 			{ map_00_scr_offsets, map_01_scr_offsets };

const unsigned char l_enems_chr_rombank [] = 	{ LIB_ENEMS_0_BANK, LIB_ENEMS_1_BANK };
const unsigned int l_enems [] = 				{ LIB_ENEMS_0_ADDR, LIB_ENEMS_1_ADDR };
const unsigned int l_hotspots [] = 				{ LIB_ENEMS_0_ADDR + HOTSPOTS_OFFSET_0, LIB_ENEMS_1_ADDR + HOTSPOTS_OFFSET_1 };

const unsigned char l_music [] = 				{ MUSIC_INGAME, MUSIC_INGAME };
```

Los cerrojos, con el detalle del capítulo 11, que en las ruinas tampoco hay ninguno:

```c
	#if MAP_01_N_LOCKS == 0
		#define map_01_locks 0
	#endif
	const unsigned char * const l_locks [] = 	{ map_00_locks, map_01_locks };
	const unsigned char l_n_bolts [] = 			{ MAP_00_N_LOCKS / 2, MAP_01_N_LOCKS / 2 };
```

Compila, trampa, y Lala aparece en casa de Cheril. Ni un tile en común.

### ¿Y las tablas?

Cada tileset tiene además su tabla de metatiles (`ts1_tmaps`), que dice con qué cuatro tiles se hace cada bloque. Son 384 bytes, y están en los bancos fijos. Con dos no pasa nada. Con diez son casi 4 KB.

Se pueden mandar a un banco con `TMAPSOUT` en el guion de `smsgfx` y `LEVEL_TMAPS_RAM` a `384` en `config.h`. Entonces, al empezar el nivel, se copia a la RAM la que toca. Cheril y Espitene lo hacen así.

## El portadón

En el capítulo 7 la portada podía ser un dibujo, pero tenía que compartir los colores y los tiles con el castillo. Este dibujo trae **los suyos**: 256×192 píxeles, 16 colores para él solo y toda la VRAM.

![El portadón](./img/14_portada.png)

La diferencia es que tiene su propio guion, `portada.spt`. La orden es la misma, `SCREEN`, que coge el dibujo, lo corta en tiles de 8×8, quita los repetidos y apunta dónde va cada uno:

```
OPEN portada.png
SCREEN portada, 0, 0, 32, 24, ../dev/assets/portada_nt.bin
```

Salen dos archivos: los tiles y el **plano** de la pantalla, que son 1.536 bytes. Una pantalla tiene 768 casillas y sólo caben **448** tiles distintos, así que el dibujo necesita zonas lisas o repetidas: cielo, negro, sombras grandes. Este usa 303. Si te pasas, `smsgfx` protesta.

Si tu dibujo es sencillo, pon `RLE` al final de la línea de `SCREEN` para comprimir el plano, y cárgalo con `lib_unrle_vram` en vez de `lib_vram`. Los de Cheril se quedan en menos de 500 bytes. Con un dibujo muy variado no se puede, y `smsgfx` te lo dirá con esta frase tan críptica: `no free byte value for the RLE tag`.

En `dev/my/pres.h`, el caso del título queda así:

```c
		case PRES_TITLE:
			lib_vram (LIB_PORTADA_TILES, 0x0000);		// los tiles
			lib_vram (LIB_PORTADA_NT, 0x3800);			// el plano de la pantalla
			pal_bg (por_pal_bg);
			music_play (MUSIC_TITLE);
			break;
```

Pero, claro, acabamos de pisar la fuente, el castillo **y los sprites**, que también son tiles. Hay que dejarlo todo como estaba. Al final de la función, después de `ppu_off ();`:

```c
	if (what == PRES_TITLE) {
		lib_vram (LIB_BG_TILES, 0x0000);
		lib_vram (LIB_SPR_TILES, 0x2000);
	}
```

El texto `PULSA BOTON 1!` está pintado en el dibujo. Si lo quisieras escribir con `pr_str`, los tiles de la fuente tendrían que ir en el paquete. Es lo que hace Cheril en `screens.spt`.

## El cartucho grande

¿Y si lo que se llena son los bancos de datos? Entonces sale esto otro de `agnes_lib`, al empaquetar. Antes de comprar un armario más grande, mira `res_report.txt` y pregúntate qué es lo gordo. Casi siempre es lo mismo:

* **Música.** 7 KB por canción no es raro. ¿De verdad hacen falta ocho?
* **Pantallas completas.** Esta portada son 11 KB.
* **Tiles repetidos** entre tilesets, como nuestra fuente.

Y si aun así no llega, se puede hacer un cartucho de **256 KB**. Son dos sitios:

* `@rom 256` en `res.lst`
* `kb=256` en la última línea de `build.bat`, donde pone `kb=128`

Espitene es así. La consola aguanta más, pero las leyes de la pereza recomiendan quedarse en lo mínimo.

## Por dónde empezar a tirar

Cuando algo no quepa, este es el orden, de barato a caro:

| Se llena | Prueba esto |
|---|---|
| Fijos | 1. `CODE_BANK`. 2. `pres.h` y tus funciones lentas, `BANKED`. 3. Los textos, con `cstr2bin`. 4. Las tablas de metatiles, con `TMAPSOUT`. 5. Apagar en `config.h` lo que no uses |
| Datos | 1. `res_report.txt` y a buscar lo gordo. 2. `RLE` en las pantallas. 3. `@rom 256` |
| RAM | 1. `MAP_W` y `MAP_H` ajustados a tu mapa más grande. 2. Menos cosas persistentes. 3. Menos `MAX_BULLETS` y `MAX_COCOS`. 4. Tus propias listas |
| VRAM | 1. Menos tiles distintos. 2. Tiles y sprites por nivel. 3. El protagonista por goteo, que está en el capítulo siguiente |

## Vamos al lío

### 1. Mira tu nevera

Compila tu güego y apunta los tres números: fijos, RAM y el banco más lleno. Hazlo una vez por semana. Es mejor enterarse con 3 KB libres que con menos 895.

### 2. Tu portadón

Haz el tuyo. Dibuja a 256×192, con 16 colores de la paleta de la consola (componentes 0, 85, 170 y 255) y con zonas lisas. Recuerda que los 8 píxeles de la izquierda no se ven cuando hay scroll.

### 3. La mudanza completa

En las ruinas, enciende `CODE_BANK` y manda `pres` al banco. Ya tienes todo para hacerlo, y nada de lo que hay dentro de `pres` se salta las normas. ¿Por qué? Porque `lib_vram` va y vuelve sola.

### 4. Final feliz

Haz otro dibujo para `PRES_THE_END`. Reutiliza lo del título: otro `SCREEN` en el mismo guion y otra línea en `res.lst`. Los dos dibujos comparten tiles y paleta, así que suman juntos para el límite de 448.

## Resumiendo

* Cuatro sitios: fijos, bancos, RAM y VRAM. Que sobre en uno no ayuda a otro.
* `agnes_lib` te dice cómo vas cada vez que compilas.
* `CODE_BANK` y `@codebank` mandan código al banco 2. `BANKED` manda el tuyo.
* Desde un banco de código, los datos se leen con `lib_vram`, `lib_copy` y `bank_copy`.
* `LEVEL_GFX_SETS` le da a cada nivel sus tiles.
* `SCREEN` convierte un dibujo entero en una pantalla.

Queda el último capítulo. En él sale un erizo rosa con 256 KB, dieciocho niveles y muy pocas ganas de respetar los límites.

[← Capítulo 13: Vista genital](./tutorial-cap13.md) · [Índice](./README.md) · [Capítulo 15: Cosas de mayores →](./tutorial-cap15.md)
