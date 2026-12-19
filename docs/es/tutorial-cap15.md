# Capítulo 15: Cosas de mayores

## Hemos llegado

Si has seguido el tutorial entero, ya sabes hacer un güego. Este capítulo es el postre.

**Espitene**, en `games/03_espitene`, es un erizo rosa que corre, rueda, pierde anillos y se enfrenta a su gemelo feo. Son 18 niveles en un cartucho de 256 KB, y está hecho con **el mismo motor que Lala**. El motor no sabe nada de anillos, ni de electricidad, ni de agua. Todo eso vive en `dev/my/`.

![Espitene](./img/15_espitene.png)

Vamos a robarle cinco trucos. Los tres primeros los ponemos en el **parque** del capítulo 10, con todo encendido. El cuarto, en las **ruinas** del 14. Si los tienes a mano, mejor.

## Truco 1: los anillos

En los güegos de erizos, si te dan y llevas anillos, pierdes los anillos. Si no llevas, pierdes la vida. Es una idea buenísima, porque con un solo anillo ya te sientes protegido.

En el parque, Lala recoge **caramelos** que, aparte de una vida cada diez, no sirven para nada. Pues ya sirven. El gancho `on_player_hit.h` se ejecuta cuando un bicho te ha tocado, **antes** de que el motor te haga daño, y `en_sg_2` dice si te lo va a hacer. Si la ponemos a 0, nos libramos:

```c
// Con caramelos no duele: los pierdes todos y ya está
if (en_sg_2 && caramelos) {
	caramelos = 0;
	pflickering = 100;
	sfx_play (SFX_PHIT, 0);
	en_sg_2 = 0;
}
```

`pflickering` son los cuadros que pasas parpadeando, sin que te puedan dar otra vez. Sin eso, el mismo bicho te daría otra vez en el cuadro siguiente, ya sin caramelos.

Los pinchos van por `on_player_spike.h` y los tiros por `on_player_coco.h`. Son iguales, pero ahí no hace falta mirar `en_sg_2`.

Espitene hace esto mismo, y además el anillo **sale volando**, rebota por el suelo y lo puedes volver a coger. Eso son cien líneas, en `my/ring.h`, y está contado paso a paso en su [`README_NES.md`](../../games/03_espitene/README_NES.md) (en inglés). Cuando quieras aprender a hacer un objeto tuyo que se mueva solo, empieza por ahí.

## Truco 2: un jefe

Un jefe es un bicho que hace **una coreografía**. Los de Espitene siguen un guion, y los escribimos en un archivo de texto:

```
BEGIN fantasmon
	:OTRA
	SPEED 1
	LEFT 4
	FIRE
	RIGHT 4
	FIRE
	IDLE 1
	SPEED 4
	DOWN 5
	SPEED 1
	IDLE 2
	UP 5
	RETURN OTRA
END
```

Se lee solo. Va a la izquierda, dispara, vuelve, dispara, se lo piensa, **cae a plomo**, se queda un rato en el suelo y sube. Y otra vez.

| Orden | Qué hace |
|---|---|
| `LEFT n`, `RIGHT n`, `UP n`, `DOWN n` | Avanza n tiles, de 1 a 7. Para más, dos seguidas |
| `UP LEFT n`, `DOWN RIGHT n`… | En diagonal |
| `SPEED n` | A cuánto va desde ahora, en píxeles por cuadro: 1, 2, 4 u 8 |
| `IDLE n` | Se para n medios segundos, de 1 a 7 |
| `FIRE` | Dispara hacia Lala |
| `EXTERN n` | Llama a tu función `do_extern_action (n)`, en `my/extern.h`. Para lo que se te ocurra |
| `:NOMBRE` y `RETURN NOMBRE` | Vuelve a esa marca. Todos los guiones tienen que acabar con un `RETURN` |

Los jefes no miran el mapa. Atraviesan paredes tan campantes, así que las cuentas las echas tú: lo que bajen, que lo suban.

### El dibujo, y un problema

Nuestro jefe es el **Fantasmón**: el fantasma del parque, pero hinchado a 32×32.

![El Fantasmón](./img/15_jefe.png)

Copia `jefe.png` de [`docs/es/ejemplos/cap15`](./ejemplos/cap15) a `gfx/` y mételo en `gfx/gfx.spt`, antes de la parte del marcador:

```
OPEN jefe.png
SPRITES ssje, 0, 0, 4, 4, 2, 1, -8, -16
```

Son celdas de 4×4 caracteres. El `-8, -16` hace que el dibujo sobresalga de la caja de 16×16, que es con lo que se choca: 8 píxeles por cada lado y 16 por arriba.

Compila y mira lo que dice `smsgfx`:

```
Warning: 203 sprite tiles: only 192 fit from tile 256 (the rest would be written over the screen)
```

No cabe. Los sprites tienen 192 tiles de VRAM y vamos por 203. Vamos con el truco 3.

## Truco 3: el protagonista por goteo

Lala tiene 3 dibujos, y sus espejos, así que 6. Son 36 tiles ocupados todo el rato, y en cada momento sólo se ve **uno** de los seis. ¡Qué derroche!

La solución es reservar sitio **para un solo dibujo**, 6 tiles, y copiar ahí el que toque cada vez que cambie. Cheril tiene 22 posturas y en VRAM ocupa 6 tiles. Espinete, igual.

En `gfx.spt`, añade `STREAM` a la línea de Lala:

```
SPRITES sspl, 0, 0, 2, 3, 3, 1, -4, -8 FLIPPED STREAM
```

y antes de `OUTPUT`, dónde guardar los dibujos:

```
STREAMOUT ../dev/assets/spr_stream.bin
```

Van a un banco, así que en `res.lst`:

```
spr_stream  assets/spr_stream.bin
```

Y en `config.h` se lo contamos al motor:

```c
#define SPR_STREAM_RES		LIB_SPR_STREAM
#define SPR_STREAM_BUF		192
#define SPR_STREAM_VRAM		0x2000
```

`SPR_STREAM_BUF` es lo que ocupa el dibujo: 6 tiles de 32 bytes, 192. Si tu protagonista es de 2×2, son 128. `SPR_STREAM_VRAM` es donde empiezan los sprites, que en la plantilla es `0x2000`.

Compila otra vez: 175 tiles. Cabe, y no hay que cambiar ni una línea de código.

### Presentando al jefe

Una línea en `build.bat`, antes de la parte del *librarian*, para convertir el guion. Guárdalo en `dev/assets/guiones.spt`:

```
%T%\pencompiler.exe assets\guiones.spt assets\compiled_enems.h || exit /b 1
```

En `build.sh`:

```
"$T/pencompiler" assets/guiones.spt assets/compiled_enems.h
```

Sus celdas, al final de `spr_enems0`, en `metasprites.h`. Son ocho: andando, andando, parado, parado, y lo mismo para la izquierda. Como no tiene espejos, es siempre lo mismo. Ponle una coma a la línea de antes si no la tiene:

```c
	ssje_00, ssje_01, ssje_00, ssje_01, ssje_00, ssje_01, ssje_00, ssje_01		// 56: el jefe
```

En `config.h`:

```c
#define ENABLE_COMPILED_ENEMS
#define COMPILED_ENEMS_SHOOT
#define COMPILED_ENEMS_BASE_SPRID		56
#define WIN_LEVEL_CUSTOM
```

Y a colocarlo. En el Aportador, en la sala 3, quita los dos bichos que hay y pon uno de tipo **14** (en hexadecimal, que es el 20) en el tile (10, 5). El atributo es **qué guion** sigue, y el primero es el 0.

Los bichos del parque caen de un tiro. Este no. Para ahorrar, el motor ni siquiera lleva la cuenta de la vida de los bichos si todos caen a la primera, así que hay que pedírselo, en `config.h`:

```c
#define NEEDS_LIFE_GAUGE_LOGIC
```

Y ahora, los ocho golpes del jefe. En `on_entering_screen.h`:

```c
// El jefe es el primer bicho de su pantalla
if (EN_T (0) == 20) en_life [0] = 8;
```

Y en `on_enems_killed.h`, el final:

```c
if (_en_t == 20) win_level = 1;
```

![El combate](./img/15_combate.png)

Los tiros de Lala van a ras de suelo, así que sólo le das cuando baja. Eso es un jefe: te pega desde donde no llegas, y de vez en cuando se equivoca.

## Truco 4: colores que se mueven

La lava de las ruinas está quieta. Da miedo, pero poco. Podríamos animarla redibujando tiles, pero hay algo mucho más barato: **cambiar los colores** de sitio. La lava tiene tres naranjas. Si cada poco el primero pasa a ser el segundo, el segundo el tercero y el tercero el primero, la lava corre. Cuesta tres bytes por vuelta.

Hace falta saber **en qué casillas de la paleta** están los tres. `BGEFFECT` los coloca justo detrás de los de `BGPAL`, en el orden que digas. En `gfx/ts1.spt`, debajo de `BGPAL`:

```
BGEFFECT 255,163,71  231,95,19  170,85,85
```

`BGPAL` ocupa de la 0 a la 3, así que estos son la 4, la 5 y la 6. Ahora, en `dev/my/extra_vars.h`:

```c
unsigned char lava [3];
```

`extra_inits.h`:

```c
lava [0] = c_pal_bg [4]; lava [1] = c_pal_bg [5]; lava [2] = c_pal_bg [6];
```

y `effects.h`, que se ejecuta al final de cada cuadro:

```c
if (level == 1 && (real_frame_counter & 7) == 0) {
	rda = lava [2]; lava [2] = lava [1]; lava [1] = lava [0]; lava [0] = rda;
	pal_col (4, lava [0]);
	pal_col (5, lava [1]);
	pal_col (6, lava [2]);
}
```

Un cambio cada 8 cuadros. Con `& 3` hierve, y con `& 15` es puré.

![La lava, en tres tiempos](./img/15_lava.png)

Espitene lo usa para el agua, las cascadas y las luces. Y en el último mundo, para los **rayos**: cambia un color un momento antes, como aviso, y luego hace parpadear la paleta entera.

Cuidado con los colores compartidos. Si la lava usa el mismo naranja que una vasija, la vasija también correrá. Por eso conviene que los del efecto no los use nadie más.

## Truco 5: partir la pantalla

En la zona del frigorífico de Espitene hay una franja de agua abajo que se desliza mientras todo lo demás está quieto. Es una orden:

```c
hal_split (176, real_frame_counter);
```

Significa «de la línea 176 para abajo, la pantalla va desplazada lo que yo te diga». Va en `effects.h`, en todos los cuadros, y cada cuadro un píxel más. Para apagarlo, `hal_split (0, 0)`. No te olvides de apagarlo al salir de esa pantalla, o todo el güego tendrá el suelo en fuga.

Sólo afecta al fondo. Los sprites que estén en esa franja no se mueven con ella. Y con scroll vertical no pega, porque la franja está en la pantalla, no en el mapa.

## De un vistazo: dónde está cada cosa en Espitene

| Quiero saber cómo… | Mira en `games/03_espitene/dev/` |
|---|---|
| El anillo rebota | `my/ring.h` |
| Los puentes se caen a trozos | `my/bridge.h` y `my/on_tile_break.h` |
| Debajo del agua se va lento y hay que respirar | `my/espi_routines.h`, la parte de `underwater` |
| Hay interruptores que abren paso | `my/extra_hotspots.h`, los `TOGGLE` |
| Los rayos avisan antes de caer | `my/espi_routines.h` y `my/effects.h`, `elec_state` |
| El muerto da un salto y se cae de la pantalla | `my/player_kill_custom.h` y `my/player_move_custom.h`, `pdying` |
| Los jefes sueltan bombas que botan | `my/extern.h`, con `EXTERN` en `script/enembehs.spt` |
| El jefe final | `my/somari.h`, una máquina de estados de veinte líneas |
| Hay mundos y actos | `my/extra_vars.h`: `base_level`, `base_world` y `base_act` |
| Se elige la zona, y hay cinemáticas | `my/pres.h` |
| Se corre tanto y se rueda | `config.h`: `PLAYER_VX_MAX`, `PLAYER_SPINS` y `PLAYER_JUMP_TYPE_MK2` |

Lo de los mundos y actos tiene gracia. El motor sólo sabe de niveles, del 0 al 17. Tres tablas dicen a qué mundo y a qué acto corresponde cada uno, y los ganchos preguntan por `level_world` y `level_act`. Es decir: los mundos son mentira. Funciona igual.

## Vamos al lío

### 1. El caramelo volador

Cuando Lala pierde los caramelos, que salte uno. Copia `ring.h` y sus variables, y adáptalo. Es el ejercicio más difícil del tutorial, y cuando te salga ya no te hará falta ningún tutorial.

### 2. La segunda fase

Al Fantasmón le quedan 3 vidas y se enfada. Escribe otro guion, `enfadado`, y cuando `en_life [0]` llegue a 3, cámbiaselo: `en_behptr [0] = en_behptrs [1];`. Que no se te olvide hacerlo una sola vez.

### 3. Noche de tormenta

El castillo tenía un rayo en el capítulo 9. Haz que avise antes, como los de Espitene, bajando el brillo con `pal_bright (3)` un poquito antes del destello.

### 4. El tuyo

Éste no tiene solución al final del libro. Coge la plantilla, borra a Lala y haz **tu güego**. Pequeñito, de una tarde. Luego otro. El primero siempre es un churro. El segundo también, pero menos.

## Resumiendo

* `on_player_hit.h` y `en_sg_2`: decides tú si duele.
* `pencompiler` y un guion: jefes con coreografía.
* `STREAM`: un protagonista con muchos dibujos y poca VRAM.
* `BGEFFECT` y `pal_col`: animar sin animar.
* `hal_split`: dos desplazamientos en una pantalla.

## Y ya está

Se acabó. Empezamos pintando un ladrillo y hemos terminado con un jefe final.

De aquí en adelante tienes las referencias: [`config.h`](./config.md), [los ganchos](./ganchos.md), [la API](./api.md) y [las herramientas](./herramientas.md). Y tres güegos enteros, con las tripas al aire, para copiar sin vergüenza. Nosotros lo hacemos todo el rato.

Si haces algo, enséñanoslo. Sobre todo si es raro.

[← Capítulo 14: Bancos y memoria](./tutorial-cap14.md) · [Índice](./README.md)
