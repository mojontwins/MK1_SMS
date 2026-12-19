# Capítulo 6: `config.h`

## El cuadro de mandos

Tenemos gráficos, mapa y bichos. Ahora le toca al motor. En este capítulo vamos a abrir `dev/config.h`, que es donde se decide **qué partes del motor entran en tu güego y cómo se comportan**.

Ábrelo. Son más de setecientas líneas. Tranquilidad: no hay que rellenarlas. La mayoría se quedan como están, muchas son cosas que tu güego no usa, y las que de verdad vas a toquetear caben en una servilleta.

Todo son líneas como esta:

```c
#define PLAYER_LIFE 			5		// Vida máxima (con la que empieza, además)
```

Las llamamos **directivas**, y hay de dos clases:

1. **Las que tienen un valor**, como esa. Cambias el número y listo.
2. **Los interruptores**, que no llevan valor. Están encendidos si la línea está, y apagados si tiene `//` delante:

```c
#define PLAYER_HAS_JUMP				// Encendido: Lala salta
//#define PLAYER_HAS_JETPAC			// Apagado: Lala no tiene jetpac
```

Para encender uno le quitas las dos barras. Para apagarlo, se las pones. Nunca borres la línea, que mañana la echarás de menos.

Lo que está apagado **no ocupa nada**. Ni en la ROM, ni en la RAM, ni en tiempo. El compilador ni siquiera lo mira. Por eso el motor puede saber hacer tantas cosas y caber en un cartucho.

Aquí contamos lo que usa Lala y lo que casi todo el mundo toca. Lo demás, directiva a directiva, está en el [**manual de `config.h`**](./config.md). No es para leerlo de un tirón, es para ir a buscar.

## Cómo está ordenado

| Sección | Qué hay |
|---|---|
| **I. General** | Mapa, vidas, cuándo se gana, tipos de hotspot, formato del mapa |
| **II. Engine type** | Lo gordo: colisiones, tiles especiales, bichos, tiros, objetos, y si salta, vuela o nada |
| **III. Screen** | El marcador y los textos |
| **IV. Movement** | Velocidades, saltos, gravedad, celdas de animación, música y efectos |

Los comentarios están en inglés, porque el motor lleva desde 2013 dando tumbos por el mundo. Si uno empieza por `SMS:`, habla de algo que en la Master System es distinto que en la NES.

## La vida

```c
#define PLAYER_LIFE 			5
#define PLAYER_REFILL			1
```

Con cuánta vida se empieza y cuánto da cada poción. Y si en el capítulo 5 añadiste `LIMIT_LIFE`, la vida con la que se empieza es también el tope.

Un detalle de los que luego preguntan en los foros: el güego se termina cuando te dan **estando a cero**. O sea, que con un 5 aguantas cinco golpes y te matan al **sexto**. Si quieres que sean tres golpes y a la calle, pon un 2.

### ¿Y qué pasa cuando te dan?

Eso lo deciden tres interruptores:

```c
#define DIE_AND_RESPAWN						// If defined, dying = respawn on latest safe.
	//#define DIE_AND_REENTER				//     ... also, reenter screen on death
	//#define DIE_AND_REINIT				//     ... or start the level over!
#define PLAYER_FLICKERS 			100		// If defined, collisions make player flicker for N frames
```

| Qué enciendes | Qué pasa |
|---|---|
| `DIE_AND_RESPAWN` | Se para todo un segundo y Lala vuelve al **último sitio seguro desde el que saltó**. Es lo que hay ahora |
| `DIE_AND_RESPAWN` y `DIE_AND_REENTER` | Además se vuelve a entrar en la pantalla, y los bichos empiezan desde su sitio |
| `DIE_AND_RESPAWN` y `DIE_AND_REINIT` | Se empieza **el nivel entero** otra vez, con la vida que te quede. Mala leche de la de antes |
| Ninguno, y `PLAYER_BOUNCES 16` | No te mueves del sitio: te llevas el golpe, sales rebotada y sigues |

`PLAYER_FLICKERS` es el ratito en el que Lala parpadea y no le pueden dar otra vez. Va en cuadros de güego, y hay 50 en un segundo: 100 son dos segundos. **No lo quites**, que sin ese respiro un solo bicho te puede comer tres vidas sin despegarse.

## ¿Cuándo se gana?

El motor mira estas cosas **en este orden**, y se queda con la primera que esté encendida:

1. `WIN_LEVEL_CUSTOM`: se gana cuando lo digas tú, programando. Lo veremos en el capítulo 9.
2. El *scripting*, si lo usas.
3. `PLAYER_MAX_OBJECTS`: se gana al llevar ese número de objetos. Es la nuestra.
4. `SCR_END`: se gana al llegar a un sitio.

Se queda con la primera, **no las suma**. Si quieres «coger 24 piruletas *y* llegar a la salida», es cosa de la primera.

Fíjate en que en `config.h` las condiciones de ganar no tienen números, sino cosas como `(l_player_max_objects [level])`. Es porque cada nivel puede pedir lo suyo. Los números están en `dev/assets/levelset.h`, que ya visitaste en el capítulo 5.

## Moviendo a Lala

Esto es lo más agradecido de todo el archivo. Cambias un número y el güego es otro. Vamos a la sección **IV**.

Las posiciones y las velocidades van en **64avos de píxel**. Suena raro, pero es que así se puede ir a un píxel y cuarto por cuadro sin usar decimales, que al Z80 le sientan fatal. La regla: **64 es un píxel por cuadro**, y como hay 50 cuadros por segundo, **64 son 50 píxeles por segundo**.

### En horizontal

```c
#define PLAYER_VX_MAX			128		// Max. horizontal speed
#define PLAYER_AX				8		// Horizontal acceleration
#define PLAYER_RX				8		// Horizontal friction
```

* `PLAYER_VX_MAX`: la velocidad máxima. 128 son 100 píxeles por segundo, o sea, algo más de 6 tiles.
* `PLAYER_AX`: lo que gana de velocidad cada cuadro mientras aprietas. Si es pequeño, le cuesta arrancar.
* `PLAYER_RX`: lo que pierde cada cuadro cuando sueltas. Si es pequeño, patina.

![Tres formas de andar](./img/06_frenada.png)

Esto es Lala andando 0,8 segundos y soltando la cruceta, medido en el emulador con tres configuraciones. Con **128 y 128** arranca y se para en seco, como un robot. Con **2 y 1** aquello es una pista de patinaje. El **8 y 8** de serie tiene un pelín de inercia: se para en menos de un tile.

### En vertical

```c
#define PLAYER_VY_FALLING_MAX	256		// Max. velocity when falling
#define PLAYER_G				16		// Gravity
#define PLAYER_VY_JUMP_INITIAL	64
#define PLAYER_VY_JUMP_MAX		256		// Max. velocity when jumping
#define PLAYER_AY_JUMP 			16		// Jumpin acceleration
```

El salto funciona así: al apretar, Lala sale hacia arriba con `PLAYER_VY_JUMP_INITIAL`, y mientras **sigas apretando** gana impulso, durante 16 cuadros como mucho. Por eso un toquecito es un saltito. En cuanto sueltas o se acaba el impulso, manda la gravedad, `PLAYER_G`.

![Alturas de salto](./img/06_saltos.png)

También está medido. Con lo que viene de serie, Lala sube **55 píxeles**, que son 3 tiles y pico. Esto es lo que pasa si cambias **una sola cosa**:

| Cambio | Altura | En el aire |
|---|---|---|
| De serie | 55 píxeles | 1 segundo |
| `PLAYER_G` a 8 | 74 | 1,5 segundos |
| `PLAYER_G` a 24 | 48 | 0,8 segundos |
| `PLAYER_AY_JUMP` a 12 | 38 | 0,8 segundos |
| `PLAYER_VY_FALLING_MAX` a 128 | 55 | 1,2 segundos: cae flotando |

¿Ves por qué en el capítulo 3 te decíamos que midieras el salto **antes** de hacer el mapa? Con la gravedad a 24, a Lala le sobran 0 píxeles para subir 3 tiles. No llega. Y el mapa está lleno de sitios de 3 tiles.

### Otro tipo de salto

Si enciendes `PLAYER_JUMP_TYPE_MK2`, el salto es el de **MK2**: sale con toda la fuerza de golpe y, si sueltas, se frena. Es más nervioso, y el toquecito se controla mejor. Es el que usa Espitene. Tiene sus propias constantes, las que llevan `MK2` en el nombre, y las `PLAYER_VY_JUMP_*` de antes dejan de contar.

Prueba los dos. Aquí no hay respuesta buena: hay dedos distintos.

### ¿Y si no salta?

Al final de la sección **II** se elige el motor de movimiento vertical:

| Directiva | Qué hace |
|---|---|
| `PLAYER_HAS_JUMP` | Salta con el botón 2. El de Lala |
| `PLAYER_HAS_JETPAC` | Sube mientras aprietas el botón 2 |
| `PLAYER_AUTO_JUMP` | Salta sola, siempre, cada vez que toca el suelo |
| `PLAYER_SWIMS` | Flota hacia arriba, y con abajo o el botón 2 se hunde |

Puedes encender **varios** y cambiar de uno a otro en mitad del güego. Si hay más de uno, se empieza por el primero de la tabla. En el capítulo 9 haremos que Lala se beba algo y eche a volar.

## Repartiendo

Lala no puede con los bichos. En la sección **II** hay media docena de formas de arreglarlo, y la más sencilla es esta:

```c
//#define PLAYER_STEPS_ON_ENEMS				// If defined, stepping on enemies kills them
```

Quita las barras, compila, y salta encima de una araña:

![Lala pisando una araña](./img/06_pisar.png)

La araña parpadea un momento y desaparece, y Lala rebota. Si entras de nuevo en la pantalla, ahí está otra vez: para que se quede muerta hay que encender también `PERSISTENT_DEATHS`.

Los puñetazos, las patadas y los tiros los dejamos para el capítulo 10, que necesitan dibujos nuevos.

## Cuando no compila

Unas directivas dependen de otras, y tarde o temprano encenderás una que necesita algo que no está. El compilador se quejará en inglés y en mal tono:

```
fatal error: Unknown symbol: pkilled
```

`Unknown symbol` significa «me hablas de una cosa que no existe». No te fijes en el archivo que dice, que es del motor y está bien. Fíjate **en el nombre** y piensa qué es lo último que has tocado. En este caso, alguien ha encendido `KILLED_X`, que cuenta bichos muertos en el marcador, en un güego en el que los bichos no se mueren.

Estas son las parejas más habituales:

| Si enciendes… | también hace falta… |
|---|---|
| `KILLED_X` | Una forma de matar, por ejemplo `PLAYER_STEPS_ON_ENEMS` |
| `MAX_AMMO` | `PLAYER_CAN_FIRE` y `HOTSPOT_TYPE_AMMO` |
| `ENABLE_TIMER` | `TIMER_START_ON`, o no hará nada |
| `ENABLE_TEXT_BOX` | Los dibujos del marco. Capítulo 7 |
| `ENEMS_MOVE_ASM` | `PLAYER_STEPS_ON_ENEMS`, `PLAYER_CAN_FIRE` u otra forma de matar |

Las hemos probado **todas**, encendiéndolas de una en una, y lo que necesita cada una está apuntado en el [manual](./config.md).

Un consejo que vale por el capítulo entero: **cambia una cosa, compila y prueba**. Cambia otra, compila y prueba. Si enciendes siete de golpe y no compila, te lo habrás ganado.

## Probando deprisa

Para ver si la pantalla 19 funciona no hace falta cruzarse el castillo. Ya lo vimos en el capítulo 1:

```
    > build.bat -DTEST_SCR_INI=19 -DTEST_INI_X=2 -DTEST_INI_Y=3
```

Y hay una trampa de la casa: **arriba + botón 1 + botón 2** a la vez, y te pasas el nivel. Va muy bien para ver el final. Si no quieres que nadie la encuentre en la versión que vas a repartir, apágala antes de publicar:

```c
//#define ENABLE_CHEAT
```

O déjala. Encontrar trampas también era parte de la gracia.

## Vamos al lío

### 1. Lala en la Luna

```c
#define PLAYER_G				8
#define PLAYER_VY_FALLING_MAX	128
```

Compila y date una vuelta por el castillo. Saltas 4 tiles y medio y caes como una pluma. Hay sitios a los que antes no llegabas, y hay pantallas que se han vuelto facilísimas. **El mapa y el salto son la misma cosa.**

Déjalo como estaba antes de seguir. O no.

### 2. Un castillo encerado

```c
#define PLAYER_AX				2
#define PLAYER_RX				1
```

Esto es hielo por todas partes. Si lo quieres sólo en algunos tiles, para eso está `ENABLE_SLIPPERY`, y te espera en el capítulo 10.

### 3. Contando cadáveres

Enciende `PLAYER_STEPS_ON_ENEMS`, y en la sección **III** quítale las barras a estas dos:

```c
#define KILLED_X				28		//
#define KILLED_Y				4		// Kills counter character coordinates
```

Compila y pisa algo. En el marcador sale el bichito con el número de los que llevas.

### 4. La salida

Vamos a cambiar las reglas: en vez de recoger piruletas, hay que **llegar a un sitio**. En la pantalla 5, arriba a la derecha del todo, hay un cuartito cerrado con llave:

![La salida, detrás del cerrojo](./img/06_salida.png)

Busca esto en la sección **I**. Ojo, que está **dos veces**. La buena es la segunda, la de los corchetes, debajo del `#else`:

```c
	//#define SCR_END				(l_scr_end [level])
	#define PLAYER_END_X			(l_end_x [level])
	#define PLAYER_END_Y			(l_end_y [level])
	#define PLAYER_MAX_OBJECTS		(l_player_max_objects [level])
```

Quítale las barras a `SCR_END` y pónselas a `PLAYER_MAX_OBJECTS`. Si dejas las dos, ganan las piruletas, por lo del orden.

Los números ya están puestos en `dev/assets/levelset.h`: pantalla 5, casilla 3, 11.

```c
const unsigned char l_scr_end [] = 			{ 5 };
const unsigned char l_end_x [] = 			{ 3 };
const unsigned char l_end_y [] = 			{ 11 };
```

¿Por qué 11, si en el Aportador es la fila 10? Porque aquí la Y **empieza a contar en 1**, igual que en la posición inicial. Es un recuerdo de la NES y nos tropezamos todos con él.

Para probarlo sin buscar la llave, empieza dentro:

```
    > build.bat -DTEST_SCR_INI=5 -DTEST_INI_X=5 -DTEST_INI_Y=11
```

Anda hacia la izquierda, con cuidado del bicho azul, y `LO LOGRASTE!!!`.

## Resumiendo

* `config.h` dice qué entra en el güego. Lo apagado no ocupa.
* **64 es un píxel por cuadro**, y hay 50 cuadros por segundo.
* `PLAYER_AX` y `PLAYER_RX` son la personalidad al andar. `PLAYER_G` y `PLAYER_AY_JUMP`, al saltar.
* Se gana con la primera condición que esté encendida, y no se suman.
* Una cosa cada vez.

El castillo ya se mueve como queremos. Toca ponerle portada.

[← Capítulo 5: Colocando cosas](./tutorial-cap05.md) · [Índice](./README.md) · [Capítulo 7: Título, marcador y textos →](./tutorial-cap07.md)
