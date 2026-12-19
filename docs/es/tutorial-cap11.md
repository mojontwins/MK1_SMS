# Capítulo 11: Varios niveles

## Y después, ¿qué?

Hasta ahora coges las 24 piruletas y `LO LOGRASTE!!!`. Un güego de verdad te da una palmadita y te manda a otro sitio peor.

En este capítulo vamos a juntar el **castillo** y el **parque**: dos niveles, dos mapas, dos músicas y dos colores distintos, en el mismo cartucho.

![Los dos niveles](./img/11_niveles.png)

## Qué es un nivel

Para el motor, un nivel es **una columna** de `dev/assets/levelset.h`. Lo llevas abriendo desde el capítulo 5 y ya te habrás fijado en que todo va entre llaves:

```c
const unsigned char l_scr_ini [] = 			{ 24 };
const unsigned char l_player_max_objects [] =	{ 24 };
const unsigned char l_music [] = 				{ MUSIC_INGAME };
```

Son listas, y tienen un solo elemento porque sólo hay un nivel. Con dos niveles, dos elementos. El primero es el nivel 0, que para la gente es el 1.

Y ya está. Un nivel es eso: un mapa, unos bichos, una paleta, una música y un par de números. El motor es el mismo, y `config.h` también. Lo que enciendas ahí, está encendido **en todos**.

## Dos en uno

Partimos del **parque**, que es el que tiene todo encendido. En `games/parque`:

1. Cambia el nombre de `map/level0.apor`, que es el parque, a `map/level1.apor`.
2. Copia el castillo de `src/map/level0.apor` a `map/level0.apor`.

El tileset de tres filas sirve para los dos, porque las dos primeras son las de siempre. Al compilar, `apor2sms` avisará de que `ts.png` ha cambiado: el castillo lleva dentro el de dos filas. Compila igual, pero si lo abres en el Aportador, dale a `Archivo > Reimportar el tileset actual`.

Cada cosa nueva tiene que pasar por las mismas aduanas que la música en el capítulo 8: convertirla, meterla en el cartucho y apuntarla. Son cuatro archivos. Ve despacio y no te saltes ninguno.

### 1. `build.bat`: convertirlo

Hay una línea que convierte el `.apor`. Copia debajo esta, que hace lo mismo con el segundo mapa:

```
%T%\apor2sms\apor2sms.exe ..\map\level1.apor --map data\level1.map --mapadd data\maps.txt 15 MAP_01 --ene data\level1.ene --behs assets\behs1.h behs1 --header assets\level1.h LEVEL1 || exit /b 1
```

Donde la primera dice `--maplist`, esta dice **`--mapadd`**: el primero empieza la lista de mapas y los demás se van apuntando detrás.

Un poco más abajo se preparan los enemigos. Copia también ese par de líneas, cambiando los ceros por unos:

```
%T%\eneexp3.exe data\level1.ene assets\enems1.h 1 1 gencounter bin > nul || exit /b 1
move /y assets\enems1.h.bin data\enems1.bin > nul
```

Y de paso, que se convierta la canción 1 para el parque: `(00 01 04)`.

En Linux es lo mismo en `build.sh`:

```
"$T/apor2sms/apor2sms" ../map/level1.apor --map data/level1.map --mapadd data/maps.txt 15 MAP_01 --ene data/level1.ene --behs assets/behs1.h behs1 --header assets/level1.h LEVEL1
```

```
"$T/eneexp3" data/level1.ene assets/enems1.h 1 1 gencounter bin > /dev/null
mv -f assets/enems1.h.bin data/enems1.bin
```

### 2. `res.lst`: meterlo en el cartucho

Los mapas van todos juntos en `maps.bin` y ya están. Faltan los enemigos y la música:

```
enems_1     data/enems1.bin     group=levels
mus_parque  data/mus_01.psg
```

### 3. `game.c` y `config.h`: presentarlo

En `game.c`, donde se incluyen los archivos de `assets`, añade los del segundo nivel, cada uno debajo de su hermano:

```c
#include "assets/behs1.h"
#include "assets/enems1.h"
```

En `config.h`, los tamaños, arriba del todo, **antes** de la línea de `level0.h`:

```c
#include "assets/level1.h"
```

`MAP_W` y `MAP_H` se quedan con los del nivel 0. Tienen que ser los del mapa **con más pantallas**, porque de ahí sale cuánta memoria se reserva, y 30 son más que 4. Si tu segundo nivel es el grande, pon `LEVEL1_MAP_W` y `LEVEL1_MAP_H`.

Y además:

```c
#define MAX_LEVELS				2
```

```c
#define MUSIC_PARQUE			LIB_MUS_PARQUE
```

### 4. `levelset.h`: apuntarlo

Y ahora la segunda columna. Repasa el archivo de arriba abajo y ponle a cada lista su segundo valor:

```c
const unsigned char * const l_names [] = 		{ "NIVEL 1", "EL PARQUE" };

const unsigned char l_scr_ini [] = 			{ 24, 0 };
const unsigned char l_ini_x [] = 			{ 2, 1 };
const unsigned char l_ini_y [] = 			{ 4, 11 };

const unsigned char l_map_w [] = 				{ LEVEL0_MAP_W, LEVEL1_MAP_W };
const unsigned char l_map_h [] =				{ LEVEL0_MAP_H, LEVEL1_MAP_H };

const unsigned char l_player_max_objects [] =	{ 24, 4 };
const unsigned char l_player_max_enems [] = 	{ KILLABLE_ENEMS_0, KILLABLE_ENEMS_1 };

const unsigned char * const l_pal_bg [] = 		{ sms_pal_bg, sms_pal_bg };
const unsigned char * const l_pal_fg [] = 		{ sms_pal_spr, sms_pal_spr };

const unsigned char * const l_ts_tmaps [] = 	{ ts0_tmaps, ts0_tmaps };
const unsigned char * const l_ts_pals [] = 		{ 0, 0 };
const unsigned char * const l_behs [] = 		{ behs0, behs1 };
const unsigned char * const * const l_spr_enems [] = { spr_enems0, spr_enems0 };

const unsigned char l_map_chr_rom_bank [] = 	{ MAP_00_CHRROM, MAP_01_CHRROM };
const unsigned int * const l_map [] = 			{ map_00_scr_offsets, map_01_scr_offsets };
```

Los cerrojos tienen un detalle. Si un mapa no tiene ninguno, el conversor no le hace lista, y hay que decirlo. Cambia las dos líneas de `l_locks` y `l_n_bolts` por esto:

```c
	#if MAP_01_N_LOCKS == 0
		#define map_01_locks 0
	#endif
	const unsigned char * const l_locks [] = 	{ map_00_locks, map_01_locks };
	const unsigned char l_n_bolts [] = 			{ MAP_00_N_LOCKS / 2, MAP_01_N_LOCKS / 2 };
```

Y por último, enemigos, hotspots y música:

```c
const unsigned char l_enems_chr_rombank [] = 	{ LIB_ENEMS_0_BANK, LIB_ENEMS_1_BANK };
const unsigned int l_enems [] = 				{ LIB_ENEMS_0_ADDR, LIB_ENEMS_1_ADDR };
const unsigned int l_hotspots [] = 				{ LIB_ENEMS_0_ADDR + HOTSPOTS_OFFSET_0, LIB_ENEMS_1_ADDR + HOTSPOTS_OFFSET_1 };

const unsigned char l_music [] = 				{ MUSIC_INGAME, MUSIC_PARQUE };
```

Si se te olvida una, **el compilador no se queja**. El motor leerá lo que haya detrás de la lista, que puede ser cualquier cosa, y el segundo nivel saldrá negro, o mudo, o en otra dimensión. Cuando un nivel salga raro, cuenta las comas.

Compila, dale a la trampa (arriba + botón 1 + botón 2) y ahí está el parque.

## Cambiarle el color

Los dos niveles usan los mismos tiles, pero nadie ha dicho que tengan que ser del mismo **color**. Es el truco más viejo y más rentable que hay: los dibujos son los mismos, y cambiando 16 bytes tienes otro sitio.

`sms_pal_bg` la escribe `smsgfx` en `dev/assets/gfx_sms.h`:

```c
const unsigned char sms_pal_bg [16] = { 0x00, 0x39, 0x05, 0x3E, 0x28, 0x06, 0x13, 0x27, 0x14, 0x3C, 0x3B, 0x0E, 0x02, 0x08, 0x34, 0x00 };
```

Cada número es un color. Se cuenta cuánto tiene de rojo, de verde y de azul, de 0 a 3, y se suma así:

> rojo + verde × 4 + azul × 16

`0x3C`, que es 60, son 0 de rojo, 3 de verde y 3 de azul: el cian de los ladrillos. Si en su lugar ponemos 3 de rojo, 1 de verde y 1 de azul, sale 23, que es `0x17`: rojo.

Copia la lista en `levelset.h`, justo encima de las paletas, con otro nombre, y cámbiale los cian y los azules:

```c
// Como sms_pal_bg (assets/gfx_sms.h), con los cian y los azules en rojo
const unsigned char pal_noche [] = {
	0x00, 0x2B, 0x05, 0x3E, 0x12, 0x06, 0x13, 0x27, 0x14, 0x17, 0x3B, 0x0E, 0x02, 0x08, 0x01, 0x00
};
```

Y úsala:

```c
const unsigned char * const l_pal_bg [] = 		{ sms_pal_bg, pal_noche };
```

¿Que cómo se sabe cuál es cuál? Se puede razonar, o se puede ir cambiando uno, compilar y mirar qué se ha puesto feo. Nosotros hacemos lo segundo.

**Ojo:** el orden lo decide `smsgfx` según se va encontrando los colores en los dibujos. Si cambias los tiles, puede cambiar. Deja las paletas para el final.

## Lo que se arrastra y lo que no

Al pasar de nivel, el motor:

| Se queda | Se pone a cero |
|---|---|
| La vida | Los objetos |
| | Las llaves |
| | Los bichos eliminados |
| | Todo lo que tú pongas en `extra_inits.h` |

Si quieres que cada nivel empiece con la vida llena, es una línea en `extra_inits.h`:

```c
plife = PLAYER_LIFE;
```

Y si quieres que algo **no** se borre, como los puntos, no lo pongas ahí. Ponlo en `game.c`, al lado de `level = 0;`, que sólo se ejecuta al empezar la partida.

### Ganchos por nivel

Los ganchos son los mismos en todos los niveles, pero la variable `level` te dice en cuál estás. ¿La tormenta del capítulo 9, sólo en el castillo?

```c
if (level == 0) {
	// …lo de la tormenta
}
```

Cuidado con las recetas que miran `n_pant`. La pantalla 24 del castillo no es la 24 del parque, y hay que preguntar por las dos cosas.

### Seguir donde estabas

Si el güego es largo, que el `GAME OVER!` te mande al principio es muy de los ochenta, pero no hace falta. En `game.c`, al empezar cada partida, está esto:

```c
		level = 0;
		plife = PLAYER_LIFE;
```

Quita la primera línea y la partida nueva empezará **en el nivel en el que te quedaste**. Pero entonces, al terminar el güego, hay que volver al principio a mano. Busca `pres (PRES_THE_END);` y ponle detrás:

```c
				level = 0;
```

## ¿Cuántos caben?

Los 30 cuartos del castillo son menos de 6 KB. Los enemigos, medio más. En el cartucho de 128 KB de la plantilla caben una docena de castillos sin despeinarse, y si no, se hace de 256 cambiando un número, como Espitene, que tiene **18 niveles**.

Lo que se acaba antes es el **tileset**: 48 tiles para todos. Para que cada nivel tenga los suyos hay que cargarlos al entrar, y eso se llama `LEVEL_GFX_SETS` y está en el capítulo 14.

## Vamos al lío

### 1. Del revés

Cambia el orden: que se empiece por el parque. Es un nivel más fácil y enseña los mandos. Hay que cambiar las columnas de sitio en `levelset.h`, **y nada más**. Si lo consigues a la primera, has entendido el capítulo.

### 2. El mismo mapa, de noche

Haz un tercer nivel que use **el mismo mapa** que el primero, con otra paleta, otra música y otros bichos. En Espitene lo hacemos: es gratis, y el jugador, que se creía que ya se lo sabía, se lleva un susto.

El Aportador ayuda: `Mapa > Usar el mapa de otro proyecto…` hace que dos `.apor` compartan el mapa y cada uno tenga sus enemigos.

### 3. Un final para cada uno

En `my/pres.h`, en el cartel de nivel, pon debajo del nombre una frase distinta según `level`. Ya sabes: `if (level == 1)`…

## Resumiendo

* Un nivel es **una columna** de `levelset.h`.
* `--maplist` para el primer mapa, **`--mapadd`** para los demás.
* `MAP_W` y `MAP_H`, los del mapa más grande.
* Si algo sale raro, cuenta las comas.
* Cambiar la paleta es el nivel más barato del mundo.

Ya no nos queda más que una cosa para parecer un güego caro. Que se mueva el fondo.

[← Capítulo 10: Más bichos y más trastos](./tutorial-cap10.md) · [Índice](./README.md) · [Capítulo 12: Scroll →](./tutorial-cap12.md)
