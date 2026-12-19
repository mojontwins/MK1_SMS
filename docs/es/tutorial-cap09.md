# Capítulo 9: Los ganchos

## Aquí mando yo

Con `config.h` eliges entre lo que el motor ya sabe hacer. Pero algún día querrás que pase algo que no se nos ha ocurrido a nosotros. Para eso están los **ganchos**: unos archivos, en `dev/my/`, que el motor ejecuta en momentos concretos y que vienen **vacíos** para que los llenes tú.

¿Que hay que programar? Sí, un poco. Todo lo que hay en este capítulo son trozos de menos de diez líneas. Si nunca has escrito C, léelos como si fueran castellano y ve copiando. Se pilla antes de lo que parece.

## Cómo funcionan

Un gancho no es una función. Es un cacho de código que se **pega** en medio del motor cuando se compila. Escribes las líneas a pelo, sin función ni nada alrededor. Si en `on_player_hit.h` pones esto:

```c
plife = 0;
```

pues cada vez que te dé un bicho te quedas sin vida. Ya está. Eso es un gancho.

La gracia está en saber **cuándo** se ejecuta cada uno. El motor hace lo mismo 50 veces por segundo, siempre en este orden:

![El orden de los ganchos en un cuadro](./img/09_cuadro.png)

Los **amarillos** pasan en cada cuadro, siempre. Los **verdes**, sólo si pasa algo: si hay un bicho, si coges un objeto. (Menos `player_frame_selector.h`, que va en cada cuadro.) Y los **rosas**, al cambiar de pantalla.

Los que más vas a usar:

| Gancho | Cuándo | Para qué |
|---|---|---|
| `extra_vars.h` | Nunca: es donde se declaran tus variables | Acordarte de cosas |
| `extra_inits.h` | Al empezar el nivel | Ponerlas a cero |
| `extra_checks.h` | En cada cuadro | Comprobar cosas. Es el cajón de sastre |
| `on_entering_screen.h` | Al entrar en una pantalla | Preparar algo en ella |
| `map_renderer_customization.h` | Al entrar, **antes** de dibujarla | Cambiar el mapa |
| `on_player_hit.h` | Cuando te toca un bicho | Decidir qué pasa |
| `extra_hotspots.h` | Al tocar un hotspot | Inventar objetos nuevos |
| `extra_hud_update.h` | En cada cuadro, con el marcador | Pintar cosas en pantalla |

Hay 31, y están todos en la [referencia de los ganchos](./ganchos.md).

## Lo que puedes tocar

El motor guarda todo en variables, y desde un gancho las ves **todas**. Con estas tienes para mucho rato:

| Variable | Qué es |
|---|---|
| `n_pant` | La pantalla en la que estás |
| `prx`, `pry` | Dónde está Lala, en píxeles |
| `plife`, `pobjs`, `pkeys` | Vida, objetos y llaves |
| `pkilled` | Bichos eliminados, si se pueden eliminar |
| `pad0` | Lo que se está apretando: `PAD_LEFT`, `PAD_A` (botón 2), `PAD_B` (botón 1)… |
| `pflickering` | Lo que queda de parpadeo. Mientras no sea 0, no le pueden dar |
| `frame_counter` | Un reloj: sube 1 en cada cuadro y al pasar de 255 vuelve a 0 |
| `level` | El nivel, empezando por 0 |

Se pueden leer **y cambiar**. `plife = 9;` es una trampa estupenda.

Un detalle con `pry`: **la fila de arriba es 16**, no 0. La fila del mapa en la que está Lala es `(pry >> 4) - 1`. La columna es más normal: `(prx + 4) >> 4`.

### Tus variables

Se declaran en `extra_vars.h` y se les da valor en `extra_inits.h`. Las dos cosas, siempre por separado:

```c
// En extra_vars.h
unsigned char relampago;

// En extra_inits.h
relampago = 0;
```

Usa `unsigned char`, que son números del **0 al 255**. Es lo que mejor se le da al Z80. Para cosas de usar y tirar dentro de un gancho, hay unas cuantas ya preparadas: `rda`, `rdb`, `rdc`, `rdd`. No cuentes con que conserven lo que les pusiste, porque el motor también las usa.

## Ocho recetas

Todas están probadas sobre la plantilla, tal cual viene. Ponlas de una en una.

### 1. Contrarreloj

Que haya un minuto, y si se acaba, pierdas una vida. El motor ya trae un reloj. Enciéndelo en `config.h`:

```c
#define ENABLE_TIMER
#define TIMER_INITIAL			60
#define TIMER_START_ON
//#define TIMER_RESET_ON_ENTER
```

La última, **apagada**. Si la dejas, el reloj empieza de nuevo en cada pantalla, que también está bien, pero es otro güego.

Con eso cuenta, pero ni se ve ni pasa nada al llegar a cero. Para eso, los ganchos. En `on_timer_tick.h`, que se ejecuta una vez por segundo:

```c
if (timer_zero) {
	timer_zero = 0;
	timer = TIMER_INITIAL;
	pkill = 1;
}
```

`pkill = 1;` es «mata a Lala». El motor se encarga de lo demás. Y para verlo, en `extra_hud_update.h`:

```c
oam_index = oam_spr (232, 8, HUD_TILE_DIGITS + timer / 10, 0, oam_index);
oam_index = oam_spr (240, 8, HUD_TILE_DIGITS + timer % 10, 0, oam_index);
```

![El reloj, arriba a la derecha](./img/09_reloj.png)

`oam_spr` pinta un solo sprite de 8×8. La primera línea son las decenas y la segunda, las unidades.

### 2. Y ahora, vuelve

Coger las 24 piruletas está bien. Cogerlas y **tener que volver a casa** está mejor. Enciende `WIN_LEVEL_CUSTOM` en `config.h`, y en `extra_checks.h`:

```c
win_level = (pobjs >= 24 && n_pant == 24 && prx < 64);
```

O sea: si llevas 24 o más, y estás en la pantalla 24, y pegado a la izquierda, has ganado.

Fíjate en el `>=`. Si pones `==` y el jugador coge una de más por el camino, no gana nunca. Con los «igual que» hay que tener ojo.

### 3. Un atajo

Cuando lleves 3 piruletas, se abre un hueco en la pared de la primera pantalla. En `map_renderer_customization.h`:

```c
if (n_pant == 24 && pobjs >= 3) {
	map_buff [COORDS (7, 1)] = 0;
	map_buff [COORDS (7, 2)] = 11;
}
```

![Antes y después](./img/09_atajo.png)

`map_buff` es la pantalla entera, 192 tiles. `COORDS (x, y)` dice cuál. Aquí las coordenadas son las del Aportador, con la Y desde 0. Como este gancho va **antes** de dibujar, sólo hay que cambiar el número: el dibujo y el comportamiento salen solos.

Pero si quieres que el cambio se vea **mientras estás dentro**, hay que pintarlo. Desde cualquier otro gancho:

```c
_x = 7; _y = 1; _t = 0; map_set ();
```

Sólo uno o dos por cuadro, que no da tiempo a más.

### 4. La piruleta de la guarda

Si te da un bicho y llevas piruletas, pierdes **una piruleta** en vez de una vida. En `on_player_hit.h`:

```c
if (en_sg_2 && pobjs) {
	-- pobjs;
	en_sg_2 = 0;
	pflickering = PLAYER_FLICKERS;
	sfx_play (SFX_PHIT, 0);
}
```

`en_sg_2` es la clave: vale 1 si el motor va a hacerte pupa. Si lo pones a 0, te libras. Este es el truco de los anillos de Espitene, que no se parece a ningún otro güego.

Ahora piensa un segundo. Si cada golpe se come una piruleta, y hay 26, y hacen falta 24… al **tercer golpe ya no se puede ganar**. Y el güego no lo dice. Soluciones: pedir menos piruletas, que la perdida vuelva a su sitio, o poner más en el mapa. Programarlo son cinco líneas. Lo que cuesta es pensar en las consecuencias, y eso es diseñar.

### 5. Arañas con mal pronto

Que las arañas vayan a la mitad de velocidad hasta que te acerques a su altura, y entonces aprieten. En `enems_custom.h`, que se ejecuta por cada bicho vivo:

```c
if (_en_t == 1) {
	en_status [gpit] = (DELTA (pry, _en_y) > 32);
}
```

`_en_t` es el tipo: sólo les pasa a las arañas. `en_status` a 1 significa «muévete un cuadro sí y otro no». `DELTA` es la distancia entre dos números. Dos tiles, en este caso.

Va bien con arañas de velocidad **2 y 4**. Las del bicho que se está mirando empiezan todas por `_en_`: `_en_x`, `_en_y`, `_en_mx`, `_en_my`…

### 6. Tormenta

De vez en cuando, un relámpago. En `extra_vars.h`, `unsigned char relampago;`. En `extra_inits.h`, `relampago = 0;`. Y en `effects.h`:

```c
if (relampago) {
	-- relampago;
	pal_bright ((relampago & 4) ? 7 : 4);
	if (relampago == 6) sfx_play (SFX_BREAKB, 0);
} else if (!paused && real_frame_counter == 0 && (rand8 () & 1)) {
	relampago = 16;
}
```

![Relámpago](./img/09_rayo.png)

`pal_bright` cambia el brillo de toda la pantalla: 0 es negro, 4 lo normal y 8 blanco. `rand8 ()` es un número al azar, y con `& 1` nos quedamos en cara o cruz. Cada 5 segundos tira la moneda. El trueno llega un poco después del destello, como es debido.

### 7. Una pócima para volar

Esta es nuestra favorita. Lala se bebe algo y en vez de saltar **vuela**.

En `config.h`, enciende `PLAYER_HAS_JETPAC` **sin apagar** `PLAYER_HAS_JUMP`. Así el güego lleva los dos motores dentro, y empieza con el de saltar.

Nos hace falta un hotspot nuevo, el tipo **4**. En `extra_hotspots.h`, **fuera** del comentario que hay:

```c
case 4:
	vertical_engine_type = ENGINE_TYPE_JET_PAC;
	rda = SFX_USE;
	break;
```

En `rda` se pone el efecto que tiene que sonar. Si lo dejas a 0, el objeto no se coge.

Y hay que darle un dibujo en `spr_hs`, en `metasprites.h`. El tipo 4 es el quinto de la lista. Aprovechamos la poción:

```c
const unsigned char * const spr_hs [] = {
	0, ssit_02, ssit_01, ssit_00, ssit_00
};
```

En el Aportador, pon un hotspot de tipo 4 donde quieras. Bébetelo y mantén apretado el botón 2:

![Lala volando](./img/09_pocima.png)

Le dura hasta que acabe el nivel. ¿Quieres que dure diez segundos? Una variable, un reloj, y `vertical_engine_type = ENGINE_TYPE_JUMP;` cuando llegue a cero. Ya tienes todas las piezas.

### 8. Lala se aburre

Lo prometido es deuda. El dibujo del protagonista se elige en `player_frame_selector.h`. Este gancho **no viene vacío**: mira si está en el suelo, si anda o si salta, y deja en `psprid` el número de la celda.

Vamos a añadirle algo **al final**. Si Lala lleva 4 segundos quieta, que mire a un lado y a otro:

```c
// Si lleva un rato quieta, mira a un lado y a otro
if (pad0 || !ppossee) aburrida = 0;
else if (aburrida < 200) ++ aburrida;

if (aburrida == 200 && (frame_counter & 32)) {
	if (pfacing) psprid -= CELL_FACING_LEFT; else psprid += CELL_FACING_LEFT;
}
```

Con su `unsigned char aburrida;` en `extra_vars.h` y su `aburrida = 0;` en `extra_inits.h`.

`ppossee` significa que pisa suelo. Y `frame_counter & 32` es un truco muy viejo: vale 0 durante 32 cuadros y distinto de 0 durante los 32 siguientes. Es la forma más barata del mundo de hacer que algo alterne.

Si le dibujas a Lala una celda nueva de bostezar, sólo tienes que añadirla a `spr_player` y poner aquí su número.

## Cosas que muerden

El compilador es viejo y la máquina también. Esto te ahorra unas cuantas tardes:

* **`unsigned char` va de 0 a 255 y da la vuelta.** 255 más 1 es 0. Y 0 menos 1 es 255, que es mucho peor.
* **Nada de decimales.** Ni `float` ni nada que se le parezca.
* **Multiplicar y dividir es lento.** Si es por 2, 4, 8 o 16, usa `<<` y `>>`. Un par de divisiones por cuadro, como las del reloj, no pasa nada.
* **No les des valor a las variables al declararlas.** Para eso está `extra_inits.h`. Si no, la segunda partida empezará con lo que quedó de la primera.
* **Los ganchos son trozos pegados.** Si dejas una llave sin cerrar, el error saldrá en un archivo del motor que no has tocado. Busca primero en lo tuyo.
* **Los textos, pocos.** Tu código y el motor comparten 32 KB. Cuando se llenan hay que hacer mudanza, y eso es el capítulo 14.

Y si algo no funciona, el truco más viejo: haz que **pase algo que se vea**. `pal_bright (8);` en medio de un `if` te dice si el `if` se cumple. No hay depurador más rápido.

## Vamos al lío

1. Junta la **1** y la **2**: un minuto y medio para coger 10 piruletas y volver. Ya es un güego distinto, con el mismo mapa.
2. Haz que la pócima dure **10 segundos**, y que se vea cuánto queda.
3. Haz que en la pantalla del cuartito haya **tormenta**, y en las demás, no. Pista: `n_pant`.
4. Inventa una regla que no hayas visto en ningún sitio. Tiene que caber en diez líneas. Que la pruebe otra persona **sin explicársela**. Si la entiende sola, te la quedas.

## Resumiendo

* Un gancho es código que se pega dentro del motor. El nombre dice cuándo.
* Variables en `extra_vars.h`, valores en `extra_inits.h`.
* `extra_checks.h` para lo de siempre, `on_*` para cuando pasa algo.
* `map_buff` antes de dibujar, `map_set ()` después.
* `en_sg_2 = 0;` y te libras del golpe.

Con esto se pueden hacer cosas muy serias. Lo que hace distintos a Cheril, a Helmet y a Espitene está en sus ganchos. Ábrelos y copia sin vergüenza. En el capítulo 10 volvemos al motor, que tiene un zoo entero ahí dentro esperando a que le abras la puerta.

[← Capítulo 8: Música y efectos](./tutorial-cap08.md) · [Índice](./README.md) · [Capítulo 10: Más bichos y más trastos →](./tutorial-cap10.md)
