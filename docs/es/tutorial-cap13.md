# Capítulo 13: Vista genital

## ¿Vista qué?

Si el suelo está abajo y el cielo está arriba, la vista es lateral. Si lo que se ve es el casco del muñeco, como si la cámara colgase del techo, la vista es **genital**. Los libros serios la llaman *cenital*. Nosotros no somos un libro serio.

En vista genital no hay gravedad ni saltos: se anda en cuatro direcciones y punto. A cambio hay tiros, laberintos, rocas que se empujan y soldados que van a lo suyo. Es la vista de **Sgt. Helmet's Training Day**, que está en `games/01_sgt_helmet`.

![Sgt. Helmet, a tres horas del día](./img/13_helmet.png)

En este capítulo hacemos una miniatura, **Patrulla**, con los dibujos del Sargento. Y después le abrimos la tripa al güego de verdad para ver qué tiene por dentro.

![Patrulla: las cuatro pantallas, de arriba abajo](./img/13_patrulla.png)

Se empieza en la sala 3, abajo del todo. Hay tres detonadores que recoger, dos cerrojos, una llave y un fantasma.

## Montando la patrulla

Haz una copia de la plantilla en `games/patrulla`. En [`docs/es/ejemplos/cap13`](./ejemplos/cap13) tienes todo esto:

| Archivo | Cópialo en | Qué es |
|---|---|---|
| `ts.png` | `gfx/ts.png` | El tileset del Sargento: 48 tiles en tres filas |
| `ss.png` | `gfx/ss.png` | El Sargento, los enemigos, los objetos, la bala y la explosión |
| `hud_spr.png` | `gfx/hud_spr.png` | Los iconos y los números del marcador |
| `font.png` | `gfx/font.png` | La fuente |
| `gfx.spt` | `gfx/gfx.spt` | El guion de `smsgfx`, ya hecho |
| `patrulla.apor` | `map/level0.apor` | El mapa, de 1×4 pantallas |

En `dev/assets/levelset.h`, la posición inicial (recuerda que sale dos veces y la buena es la segunda) y el número de objetos:

```c
	const unsigned char l_scr_ini [] = 			{ 3 };
	const unsigned char l_ini_x [] = 			{ 7 };
	const unsigned char l_ini_y [] = 			{ 10 };
```

```c
const unsigned char l_player_max_objects [] =	{ 3 };
```

Todavía no compiles, que el Sargento no es Lala y hay que presentárselo al motor.

## Doce celdas

Lala sólo mira a dos lados. El Sargento mira a cuatro, así que lleva cuatro juegos de dibujos, de tres celdas cada uno:

![Las doce celdas, con el orden en que van en spr_player](./img/13_celdas.png)

Vamos a `dev/assets/metasprites.h`. Borra lo que hay y pon esto:

```c
// El sargento: derecha, izquierda, arriba y abajo
const unsigned char * const spr_player [] = {
	sspl_00, sspl_01, sspl_02,
	sspl_03, sspl_04, sspl_05,
	sspl_06, sspl_07, sspl_08,
	sspl_09, sspl_10, sspl_11
};

// Enemigos. Los mismos dibujos para los dos lados
const unsigned char * const spr_enems0 [] = {
	ssen_00, ssen_01, 0, 0, ssen_00, ssen_01, 0, 0,		// 1
	ssen_02, ssen_03, 0, 0, ssen_02, ssen_03, 0, 0,		// 2
	ssen_04, ssen_05, 0, 0, ssen_04, ssen_05, 0, 0,		// 3
	ssen_06, ssen_07, 0, 0, ssen_06, ssen_07, 0, 0,		// 4
	ssgh_00, ssgh_01, 0, 0, ssgh_00, ssgh_01, 0, 0,		// 32: fantasma
	0, 0, 0, ssex_00									// 43: explosion
};

// Hotspots: nada, detonador, tarjeta, hamburguesa
const unsigned char * const spr_hs [] = {
	0, ssit_01, ssit_02, ssit_00
};
```

Fíjate en que ya no hay celdas `_a` ni `_b`. Los dibujos que miran a la izquierda vienen en la hoja, no los fabrica `smsgfx` dando la vuelta a los otros. Al Sargento hay que dibujarle el fusil en la mano buena.

Ahora hay que decir en qué celda empieza cada dirección. Busca en `config.h` la sección de las celdas. El primer bloque, el que está dentro de `#ifdef PLAYER_TOP_DOWN`, es el nuestro:

```c
	#define CELL_FACING_RIGHT 	0
	#define CELL_FACING_LEFT 	3
	#define CELL_FACING_UP 		6
	#define CELL_FACING_DOWN 	9
```

El motor pone en `pfacing` uno de esos cuatro números según hacia dónde mires. Lo que falta es elegir **cuál de las tres celdas** toca, y eso es cosa de `dev/my/player_frame_selector.h`, que viste en el capítulo 9. Vacíalo y pon:

```c
// Tres dibujos por lado: 0, 1 y 2. Quieto es el 1, y andando 1, 0, 1, 2
psprid = pfacing + 1;
if (pvx || pvy) {
	rda = (frame_counter >> 2) & 3;
	if (rda == 1) -- psprid; else if (rda == 3) ++ psprid;
}
```

Con tres dibujos salen cuatro pasos, porque el del medio se usa dos veces. Pierna, quieto, otra pierna, quieto. Es el truco más viejo del mundo y funciona siempre.

## Arriba el telón

Y por fin, `config.h`. Primero se cambia de vista y se apaga todo lo que huele a plataformas:

```c
#define PLAYER_TOP_DOWN
//#define PLAYER_HAS_JUMP
```

```c
//#define DIE_AND_RESPAWN
#define PLAYER_BOUNCES
```

`DIE_AND_RESPAWN` te devolvía al sitio desde el que habías saltado. Aquí nadie salta, así que lo cambiamos por un rebote al recibir.

Después, el cuerpo:

```c
#define PLAYER_COLLISION_VSTRETCH_BG	-8
#define PLAYER_COLLISION_VSTRETCH_FG	-4
```

Esto es importante. El Sargento mide 16 píxeles de alto, pero en vista genital **la mitad de arriba es casco**. Con `-8`, para el fondo sólo cuentan los 8 píxeles de abajo, los pies. Así puede arrimarse a una pared y taparla un poco con la cabeza, y cabe por los huecos sin engancharse. El segundo número es lo mismo, pero para los bichos.

Y cómo anda:

```c
#define PLAYER_AX				24
#define PLAYER_RX				32
```

Lala acelera poco a poco y patina un pelín al frenar. El Sargento no patina: se planta. Estos valores sirven para las cuatro direcciones. La velocidad máxima, también: es `PLAYER_VX_MAX`.

## El arsenal

Todo lo demás ya lo conoces del capítulo 10:

```c
#define PLAYER_CAN_FIRE
#define BULLET_PATTERN				TIROS_FIRST
#define PLAYER_PUSH_BOXES
#define ENABLE_BREAKABLE
#define BREAKABLE_BREAKING				31
#define BREAKABLE_ERASE					1
#define ENABLE_TILE_GET
#define ENABLE_FANTY
//#define ENEMS_FLICKER
```

En vista genital algunas cosas cambian a mejor:

* Se dispara **hacia donde mires**, también arriba y abajo. No hace falta tocar nada.
* Las rocas se empujan **en las cuatro direcciones**. Con cuatro direcciones, empujar cajas pasa de estorbo a puzle.
* Los cerrojos también pueden estar arriba o abajo.

Ahora sí: `build.bat` y a correr.

![Tres cosas que hacer en la patrulla](./img/13_accion.png)

## El laberinto del vecino

Los mapas en vista genital tienen sus propias manías. Estas son las nuestras:

* **Pasillos de dos tiles.** El Sargento cabe por uno, pero hay que atinar. Uno es una puerta, y dos es un pasillo.
* **Las salidas, enfrentadas.** Si sales por la columna 7 de arriba, en la pantalla de encima la columna 7 tiene que estar libre abajo. Es la costura del capítulo 3, pero ahora por los cuatro lados.
* **Nada de rocas sin escapatoria.** Si alguien empuja la roca hasta el sitio malo, que pueda salir de la pantalla y volver. Al volver a entrar, la roca está otra vez donde la dibujaste en el mapa, salvo que enciendas las cosas persistentes.
* **El suelo, liso, pero no calvo.** Césped casi todo, y de vez en cuando una piedrecita. En el mapa de ejemplo, el tile 0 es césped y el 1 es césped con piedras.
* **Que se lea de un vistazo.** Lo que se pisa es verde, y lo que no se pisa tiene otro color. No hagas pensar al que juega con un soldado detrás.

## Misiones de verdad

Recoger tres cosas está bien, pero en la patrulla hay dos **rehenes** en la sala 0 que todavía no pintan nada. Son el tile 33, con comportamiento 34: un tile que se coge. Vamos a hacer que haya que rescatarlos.

En `config.h`:

```c
#define PERSISTENT_TILE_GET
#define WIN_LEVEL_CUSTOM
```

El primero hace que un rehén rescatado siga rescatado cuando vuelves a entrar. El segundo le dice al motor que de ganar nos encargamos nosotros. Ahora, en `dev/my/`:

`extra_vars.h`:

```c
unsigned char rehenes;
```

`extra_inits.h`:

```c
rehenes = 0;
```

`on_tile_got.h`, que se ejecuta al coger un tile:

```c
++ rehenes;
sfx_play (SFX_OBJECT, 0);
```

`extra_checks.h`, justo antes de mirar si se ha ganado:

```c
if (rehenes == 2 && pobjs == PLAYER_MAX_OBJECTS) win_level = 1;
```

Cuatro líneas, y ya es otra misión. Esto es lo que hace el Sargento de verdad, pero a lo grande.

## Con la cámara detrás

La patrulla es una columna de cuatro pantallas, así que pide scroll a gritos. Cambia `sections.txt` por

```
map level0.map
A
A
A
A
```

y compila con `build.bat scroll`. Ya está. Todo lo del capítulo 12 vale igual aquí.

El Sargento usa el otro modo, `MAP_SCROLL_VERTICAL`, que es para cuando **todo el güego** es una sola columna de pantallas y no hacen falta secciones. Si lo quieres en tu güego, en `build.bat` cambia `-DMAP_SCROLL_SECTIONS` por `-DMAP_SCROLL_VERTICAL` y borra la línea que llama a `sections`. En `build.sh`, lo mismo.

## Destripando al Sargento

Abre `games/01_sgt_helmet`. Todo lo que hay es lo que ya conoces, pero más gordo.

### Ocho niveles con tres mapas

Dibujar ocho mapas cansa mucho. El Sargento tiene **tres mapas** de 1×24 pantallas y **cinco juegos de enemigos**, y los combina en `dev/assets/levelset.h`:

| Nivel | Mapa | Enemigos | Empieza en | Luz |
|---|---|---|---|---|
| 1. FIRST BOOT! | C | 4 | 23 | día |
| 2. GET'EM SAFE | C | 4 | 17 | atardecer |
| 3. EVIL COMPUTER | A | 0 | 23 | día |
| 4. NIGHT MISSION | B | 1 | 23 | noche |
| 5. PEACE MAKER | C | 4 | 11 | noche 2 |
| 6. GHOST ARMY! | A | 2 | 23 | atardecer |
| 7. GHOST NIGHT | B | 3 | 23 | noche 2 |
| 8. BIKE RENEWAL! | C | 4 | 5 | atardecer |

Los niveles 1, 2, 5 y 8 son trozos distintos del mismo mapa. El 6 es el 3 a otra hora y con fantasmas. Nadie se queja, porque **la misión cambia**.

### La luz, gratis

Las paletas no están escritas a mano como la noche del capítulo 11. Las hace `smsgfx` a partir de un dibujo con dos filas: arriba, los colores de día, y debajo, en qué se convierte cada uno.

```
PALVARIANT night, pal_night.png
PALVARIANT dusk, pal_dusk.png
```

Eso genera `sms_pal_bg_night` y `sms_pal_spr_night`, que van tal cual a `l_pal_bg` y `l_pal_fg`. Cada luz cuesta 32 bytes.

### Las reglas

Todas están en `dev/my/`, y casi todas caben en una pantalla:

| Gancho | Qué hace ahí |
|---|---|
| `extra_routines.h` | Las misiones. Un `switch (level)` mira si has llegado a la meta, si quedan rehenes o si llevas la bomba a la moto. También pone las bombas en el ordenador |
| `on_tile_got.h` | Un rehén menos, y lo enseña en el marcador |
| `on_enems_killed.h` | Los fantasmas dan una llave y se quedan muertos |
| `on_tile_pushed.h` | Apunta adónde ha ido la roca |
| `enems_custom.h` | Y si la roca le ha caído encima a un enemigo, lo aplasta o lo empuja |
| `map_renderer_customization.h` | Salpica de detalles el césped y pinta el ordenador, las bombas, la moto y los rehenes |
| `on_entering_screen.h` | Los mensajes de cada misión |

Lo de aplastar soldados con rocas merece una parada. Son dos ganchos que se hablan con variables. El primero se entera de que ha habido un empujón:

```c
boulder_x = x1 << 4;
boulder_y = (y1 << 4) + 16;
boulder_on = 1;
```

El segundo se ejecuta para cada enemigo, y si `boulder_on` vale 1 y coinciden las casillas, adiós muy buenas. Al final del cuadro, `extra_routines.h` pone `boulder_on = 0`. El motor no sabe nada de aplastar soldados, ni falta que le hace.

El `+ 16` es porque **la Y de los bichos y la del jugador van 16 píxeles por debajo de la del mapa**. Por eso también `l_ini_y` empieza a contar en 1. Si haces cuentas con posiciones y algo te sale un tile más arriba, es esto.

### Lo demás

* La música y los efectos vienen del Amstrad CPC, hechos con WYZTracker. `wyz2vgm` los convierte.
* Hay balas limitadas (`MAX_AMMO`) y recargas, que son hotspots de tipo 4.
* Los soldados que salen de las puertas son perseguidores, enemigos de tipo 7.
* La vida va por niveles: 5 en los cortos y 10 en los largos.

## Vamos al lío

### 1. La noche

Ponle luz de noche a la patrulla. Copia `pal_night.png` de `games/01_sgt_helmet/gfx` en tu `gfx`, añade la línea `PALVARIANT night, pal_night.png` antes de `OUTPUT` y cambia las dos paletas en `levelset.h`.

### 2. Aplastasoldados

Copia el invento de la roca. Necesitas `on_tile_pushed.h`, `enems_custom.h` y las variables `boulder_x`, `boulder_y`, `boulder_dx`, `boulder_dy` y `boulder_on` en `extra_vars.h`. No te olvides de apagar `boulder_on` al final del cuadro.

### 3. El fantasma llavero

Quita la tarjeta de la sala 1 y haz que la dé el fantasma al morir. Pista: `on_enems_killed.h`, `_en_t == 6` y `++ pkeys`. Pero ojo, que el fantasma está **detrás** de los cerrojos. Tendrás que mudarlo.

### 4. Tu vecindario

Cambia el tileset por el barrio de tu pueblo, y al Sargento por tu tía con el carrito. Cuatro direcciones, tres dibujos por lado. Ya sabes cómo va.

## Resumiendo

* `PLAYER_TOP_DOWN` y fuera el salto.
* Cuatro juegos de celdas: derecha, izquierda, arriba y abajo. Los `CELL_FACING_*` dicen dónde empieza cada uno.
* Los pies chocan y la cabeza no: `PLAYER_COLLISION_VSTRETCH_BG` a `-8`.
* Mapas, enemigos y luces se combinan. Tres mapas dan para ocho niveles.
* Las misiones son `WIN_LEVEL_CUSTOM` y cuatro líneas en `my/`.

El Sargento cabe en 128 KB y le sobra sitio. Pero hay quien no: en el capítulo que viene, el cartucho se llena y hay que aprender a repartir.

[← Capítulo 12: Scroll](./tutorial-cap12.md) · [Índice](./README.md) · [Capítulo 14: Bancos y memoria →](./tutorial-cap14.md)
