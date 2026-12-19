# Capítulo 10: Más bichos y más trastos

## El zoo

Lala va por su castillo esquivando tres clases de bicho que van y vienen. Está bien para empezar. Pero el motor trae dentro hielo, trampolines, escaleras, fantasmas, sierras, cañones y unas cuantas cosas más, y todo eso está **apagado**.

En este capítulo le abrimos la puerta. Y como en el castillo no cabe más, vamos a estrenar mapa: el **Parque de atracciones de Lala**. Son cuatro pantallas, con los cacharros en las dos primeras y los bichos en las otras dos.

![El parque](./img/10_parque.png)

## Montando el parque

Haz una copia de la plantilla en `games/parque`, como en el capítulo 1, para no estropear tu castillo. En [`docs/es/ejemplos/cap10`](./ejemplos/cap10) te hemos dejado los dibujos y el mapa:

| Archivo | Cópialo en | Qué es |
|---|---|---|
| `ts.png` | `gfx/ts.png` | El tileset con una tercera fila: el marco del capítulo 7 y **siete tiles nuevos** |
| `ss.png` | `gfx/ss.png` | Los sprites de siempre y debajo los nuevos |
| `parque.apor` | `map/level0.apor` | El mapa |

En `gfx/gfx.spt`, el tileset pasa a tener tres filas:

```
METATILES ts0, 0, 0, 16, 3
```

Y en `dev/assets/levelset.h`, que se empiece por la pantalla 0 y que basten 4 piruletas:

```c
	const unsigned char l_scr_ini [] = 			{ 0 };
	const unsigned char l_ini_x [] = 			{ 1 };
	const unsigned char l_ini_y [] = 			{ 11 };
```

```c
const unsigned char l_player_max_objects [] =	{ 4 };
```

(La posición inicial sale dos veces en el archivo. La buena es la segunda.)

Si compilas ahora verás el parque, pero muerto: el hielo no resbala, la escalera no sube y no hay ni un bicho. Vamos a darle la luz.

## Los trastos

Un trasto es un tile normal y corriente con dos cosas: un **comportamiento** y un **interruptor** encendido en `config.h`. Estos son los siete del ejemplo, con el suyo:

![Los tiles nuevos, con su número y su comportamiento](./img/10_tiles.png)

Los comportamientos ya vienen puestos en el `.apor`. En tus mapas, clic derecho sobre el tile en la paleta del Aportador, como en el capítulo 3.

Enciende todo esto en la sección **II**:

```c
#define ENABLE_SLIPPERY
#define ENABLE_CONVEYORS
#define ENABLE_TRAMPOLINES
#define ENABLE_LADDERS
#define ENABLE_BREAKABLE
#define BREAKABLE_BREAKING				3
#define ENABLE_TILE_GET
```

Cada una está en su sitio, separadas. Búscalas con el buscador de tu editor. Y ahora, por partes.

### Hielo

Resbala. Cuánto, lo dicen `PLAYER_AX_ICE` y `PLAYER_RX_ICE`, que son como las del capítulo 6 pero sólo valen encima del hielo.

### Cintas

El 40 lleva a la izquierda y el 41 a la derecha, a la velocidad de `PLAYER_VX_CONVEYORS`. La que hay en alto en la primera pantalla te quiere tirar.

### Trampolín

Con sólo pisarlo sales disparada, y sin tocar nada subes **casi nueve tiles**. Es la única forma de coger la primera piruleta: súbete al trampolín y tira hacia la izquierda.

### Escaleras

Se sube y se baja con la cruceta. Lala tiene que estar **entera** delante de la escalera, y por eso en el parque hay dos columnas juntas. Con una sola también va, pero obligas a afinar, y al jugador no le hace ninguna gracia afinar mientras le persiguen.

El último tile de la escalera hace de suelo: al llegar arriba te quedas de pie encima.

### Bloques que se rompen

Aguantan `BREAKABLE_LIFE` golpes. `BREAKABLE_BREAKING` es el tile que se ve un momento mientras se rompen, y `BREAKABLE_ERASE` el que queda después. Para romperlos hace falta con qué, y eso viene enseguida.

### Caramelos

Son tiles que se cogen al pasar, como las monedas de toda la vida. La ventaja sobre los hotspots es que puedes poner **cuantos quieras**. La pega, que el motor no los cuenta: te avisa en `my/on_tile_got.h` y allá tú.

Vamos a dar una vida cada diez. En `extra_vars.h`:

```c
unsigned char caramelos;
```

En `extra_inits.h`, `caramelos = 0;`. Y en `on_tile_got.h`:

```c
++ caramelos;
if (caramelos == 10) {
	caramelos = 0;
	++ plife;
	sfx_play (SFX_USE, 0);
}
```

Si sales de la pantalla y vuelves, los caramelos están otra vez ahí. Para que no, enciende `PERSISTENT_TILE_GET`.

### Y las cajas

En el parque no hay, pero el motor las sabe mover. Enciende `PLAYER_PUSH_BOXES` y ponle al tile **14** el comportamiento **11**. Tiene que ser el 14, sí o sí. Ese tile se empuja, y se para si hay algo detrás. No se cae: si la sacas del borde, se queda flotando, muy digna.

## Los bichos

Los dibujos nuevos están debajo de los de siempre en `ss.png`:

![Los sprites nuevos](./img/10_bichos.png)

Hay que cortarlos. En `gfx/gfx.spt`, justo **antes** de la parte del `HUD`:

```
SPRITES ssfa, 0, 56, 2, 2, 2, 1, 0, 0 FLIPPED
SPRITES ssbi, 32, 56, 2, 2, 6, 1, 0, 0
SPRITES ssca, 0, 72, 2, 2, 5, 1, 0, 0
SPRCHARSET tiros, 0, 88, 2, 1
```

El fantasma mira a los dos lados, y por eso lleva `FLIPPED`. Los demás no, que son simétricos o les da igual, y así ahorramos patrones. `SPRCHARSET` es para los dibujitos de 8×8: una estrella y una bola, que serán los tiros.

### La tabla

Ahora, en `metasprites.h`, los añadimos a `spr_enems0`. Quita el final de la tabla y pon esto. Fíjate en la coma que sale detrás de la plataforma:

```c
	ssen_06_a, ssen_07_a, 0, 0, ssen_06_b, ssen_07_b, 0, 0,		// 4 (platform)
	ssfa_00_a, ssfa_01_a, 0, 0, ssfa_00_b, ssfa_01_b, 0, 0,		// 32: fantasma
	ssbi_00, ssbi_01, ssbi_03, ssbi_02,							// 40: sierra, caldero, nube
	ssbi_04, ssbi_04, ssbi_02, 0,								// 44: bola, bola, nube
	ssca_01, ssca_02, ssca_03, ssca_04,							// 48: cañones
	ssbi_05, ssca_00, 0, 0										// 52: calavera
};
```

Los números de los comentarios son lo importante. Las cuatro primeras filas son las de los bichos de siempre, a ocho por fila: del 0 al 31. O sea, que el fantasma empieza en el **32**. A eso lo llamamos la **base**, y hay que decírsela al motor:

```c
#define ENABLE_FANTY
#define FANTY_BASE_SPRID				32

#define ENABLE_SAW
#define SAW_BASE_SPRID					40

#define ENABLE_PEZONS
#define PEZONS_BASE_SPRID				52

#define ENABLE_CATACROCKS
#define CATACROCK_BASE_SPRID			44

#define ENABLE_STEADY_SHOOTERS
#define STEADY_SHOOTERS_BASE_SPRID		48
```

Igual que antes: están todas en el archivo, en su sección, y sólo hay que quitar barras y cambiar números.

Si algún día sale basura en vez de un bicho, ya sabes dónde mirar: **la base no cuadra con la tabla**. Es siempre eso.

Compila y date una vuelta. Y ahora te presentamos a cada uno.

### El fantasma (tipo 6)

Nosotros lo llamamos **fanty**. Vuela y va a por ti, pero con inercia: se pasa de largo, vuelve, se vuelve a pasar. Es imposible de quitarse de encima y facilísimo de esquivar si no te paras.

En el Aportador, con un punto basta: pon el principio y el final en la misma casilla. No usa el atributo.

`FANTY_MAXV` es la velocidad y `FANTY_A` los reflejos. Con `FANTY_COLLIDES` encendida, que es como viene, rebota en las paredes. Si la apagas, las atraviesa, como un fantasma decente. Si lo de la persecución te parece mucho, cambia `ENABLE_FANTY` por `ENABLE_HOMING_FANTY`, y sólo irá a por ti cuando te acerques.

### La sierra (tipo 8)

Sale de un escondite, recorre su camino, se esconde, vuelve por debajo y otra vez. **Mientras está escondida no hace nada.**

El camino se pone por donde va **el escondite**, y el atributo dice hacia dónde asoma: con **0** hacia arriba (o a la izquierda, si el camino es vertical) y con **2** al revés.

Lo que tapa a la sierra es un dibujo que va con ella, la celda 42 (`ENEMS_OCCLUDING_CELL`). Lo normal es poner un cuadrado del color del suelo. Como nosotros tenemos una bruja, hemos puesto **un caldero**. Es un caldero con una sierra dentro. No preguntes.

### La calavera (tipo 9)

Salta desde su sitio, cae en su sitio y espera. Entre los amigos, **pezones**, por un güego de hace mucho. Usa el mismo caldero que la sierra.

Un solo punto también. El atributo es la espera de más, de 8 en 8 cuadros: el 4 del parque son 32 cuadros, que se suman a los 50 de `PEZON_WAIT`. `PEZON_THRUST` es la fuerza del salto.

### La bola (tipo C)

Cae desde el principio hasta el final de su camino, se rompe y vuelve a empezar. El atributo es lo que espera arriba, de 32 en 32 cuadros. Con 3, dos segundos escasos.

Pon el final **en el suelo**. El motor no mira si hay suelo: la bola se rompe donde le digas, aunque sea en el aire.

### El cañón (tipo 5)

No se mueve: dispara. Hacia dónde, lo dice la dirección del camino, así que pon el final un par de casillas hacia donde quieras que tire. Las cuatro celdas son izquierda, arriba, derecha y abajo, en ese orden.

El atributo es el tiempo entre tiros, en segundos, **más uno**. Con un 1, uno cada dos segundos.

Los tiros, que se llaman **cocos**, usan el sprite que les digas:

```c
#define COCO_PATTERN					(TIROS_FIRST + 1)
```

`TIROS_FIRST` sale de aquel `SPRCHARSET tiros` del `gfx.spt`, y ese `+ 1` es el segundo dibujo, la bola rosa. Si no cambias esto, los tiros saldrán con el dibujo que pille.

### ¿Y los demás?

Perseguidores, cuchillas, monococos, boioiongs, bichos con guion… Están todos en la [tabla de tipos del manual](./config.md#los-tipos), y se encienden exactamente igual: interruptor, celdas en la tabla y base.

## Lala responde

Ya está bien de aguantar. Lala es bruja, así que va a disparar estrellas con el **botón 1**:

```c
#define PLAYER_CAN_FIRE
#define BULLET_PATTERN					TIROS_FIRST
```

Y con esto los bichos se pueden morir. Como ahora tenemos una **nube** en la celda 43, que es `ENEMS_EXPLODING_CELL`, podemos apagar el parpadeo y que exploten como está mandado:

```c
//#define ENEMS_FLICKER
```

![Estrella, caldero, nube](./img/10_disparo.png)

Cosas que puedes tocar, todas en el [manual](./config.md#puños-y-tiros):

* `ENEMS_LIFE_GAUGE`, los golpes que aguantan. Si el fantasma ha de ser más duro, `FANTY_LIFE_GAUGE`.
* `PLAYER_FIRE_RELOAD`, para que haya que esperar entre tiro y tiro.
* `PERSISTENT_DEATHS`, para que los muertos no vuelvan.

Y si disparar te parece demasiado barato, ponle límite:

```c
#define MAX_AMMO						20
#define INITIAL_AMMO					5
#define AMMO_REFILL						10
#define HOTSPOT_TYPE_AMMO				4
```

Eso son 20 estrellas como mucho, se empieza con 5, y hay un hotspot de tipo 4 que da 10 más. Acuérdate de darle un dibujo en `spr_hs`, como a la pócima del capítulo 9.

## Con moderación

Ahora que tienes el zoo abierto, la tentación es meterlo todo en la primera pantalla. No lo hagas.

* **Preséntalos de uno en uno.** La primera vez que sale un cañón, que esté solo y que se le vea disparar antes de que te pueda dar.
* **Y después júntalos de dos en dos.** Un cañón es aburrido. Un cañón que dispara justo donde bota la calavera es un problema, y los problemas son lo divertido.
* **Cada cosa gasta sitio.** El parque lleva 146 patrones de fondo de 256, y unos 170 de sprites. Vigila lo que te dice `smsgfx` al compilar.
* Los sprites se pueden dibujar a **ocho por línea**. Si pones tres bichos a la misma altura, con Lala y un par de tiros, alguno parpadeará. Eso no es cosa nuestra, es la Master System.

## Vamos al lío

### 1. Una pantalla de hielo

Pon hielo en el castillo, en un sitio donde haya que frenar a tiempo. Lo del capítulo 6 era todo el castillo encerado. Esto es mucho peor, porque el jugador se confía.

### 2. El ascensor

Haz un hueco vertical con escaleras a un lado y bolas cayendo al otro. El jugador tiene que elegir cuándo cruzar.

### 3. Tu propio bicho

Coge la calavera y píntala de otra cosa: una rana, un diablillo, una tostada. Saltan igual de bien. Cambiando sólo el dibujo y dos números, tienes un bicho que no ha visto nadie.

### 4. El parque, terminado

Coge las cuatro piruletas. Se puede, lo hemos comprobado. La segunda pide escalera y salto. La cuarta pide que el fantasma mire para otro lado.

## Resumiendo

* Un trasto es **comportamiento** más **interruptor**.
* Un bicho es **interruptor**, **celdas** en `spr_enems0` y **base**.
* Si sale basura, la base no cuadra.
* El **tipo** dice qué es, el **camino** por dónde y el **atributo** lo que cada uno entienda.
* De uno en uno, y luego de dos en dos.

Tenemos un castillo y tenemos un parque. ¿Y si fueran el mismo güego?

[← Capítulo 9: Los ganchos](./tutorial-cap09.md) · [Índice](./README.md) · [Capítulo 11: Varios niveles →](./tutorial-cap11.md)
