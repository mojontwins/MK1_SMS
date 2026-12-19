# La API: `neslib_sms` y el motor

Todo lo que puedes llamar desde tu código, en `dev/my/`, en `game.c` o en un archivo tuyo. Para saber **dónde** escribirlo, mira [los ganchos](./ganchos.md), que además tiene la lista de variables. Si es tu primera vez, mejor empieza por el [capítulo 9](./tutorial-cap09.md).

Hay dos capas:

* **`neslib_sms`** habla con la consola: sprites, colores, sonido, mandos. Funciona también sin el motor. Está en `neslib_sms/include/neslib_sms.h`.
* **El motor** habla de güegos: tiles, enemigos, cajas de texto. Está en `agnes/engine/`, y lo más delicado, en ensamble, en `sms_runtime/`.

* [Tres cosas antes de empezar](#tres-cosas-antes-de-empezar)
* [Sprites](#sprites)
* [Colores](#colores)
* [Sonido](#sonido)
* [Mandos](#mandos)
* [Tiempo y azar](#tiempo-y-azar)
* [Escribir y dibujar en el fondo](#escribir-y-dibujar-en-el-fondo)
* [La VRAM a pelo](#la-vram-a-pelo)
* [Recursos y bancos](#recursos-y-bancos)
* [Encender y apagar la pantalla](#encender-y-apagar-la-pantalla)
* [Scroll y efectos de pantalla](#scroll-y-efectos-de-pantalla)
* [El mapa](#el-mapa)
* [Choques](#choques)
* [El jugador](#el-jugador)
* [Los enemigos](#los-enemigos)
* [Tiros](#tiros)
* [Marcador, cajas y pantallas](#marcador-cajas-y-pantallas)
* [Macros](#macros)
* [Si vienes de la NES](#si-vienes-de-la-nes)

## Tres cosas antes de empezar

### 1. Hay dos maneras de pasar datos

Las funciones de `neslib_sms` reciben parámetros, como cualquier función de C:

```c
pal_col (4, 0x3f);
```

Muchas del motor, no. Leen y escriben **variables globales**, porque en un Z80 es mucho más rápido. Primero se rellenan y luego se llama:

```c
_x = 4; _y = 3; _t = 1; map_set ();
```

En las tablas, cuando una función lleva variables delante, ponlas tú antes. Y cuidado: la mayoría las **destroza**. Si vas a llamar dos veces, rellénalas dos veces.

### 2. La pantalla encendida manda

Mientras la consola está dibujando, no se puede escribir en la VRAM de cualquier manera, o salen rayajos. Así que hay dos mundos:

| | Con la pantalla **apagada** | Con la pantalla **encendida** |
|---|---|---|
| Cuándo | `pres.h`, `game.c`, entre niveles | Durante el güego |
| Textos | `pr_str`, `cls` | `pr_ul_str`, `p_t`, `ul_putc` |
| Tiles | `draw_tile` | `map_set`, `update_list_tile` |
| VRAM | `vram_write`, `lib_vram`… | `vram_job`, o esperar |

Las de la derecha no escriben: **apuntan** lo que hay que escribir en la *update list*, y la consola lo hace ella sola en el siguiente barrido. Caben 32 caracteres por cuadro, o sea, 8 tiles. Si apuntas más, pisas memoria que no es tuya.

### 3. Los sprites van al revés de lo que parece

No se «quita» un sprite. Cada cuadro se empieza de cero y se pintan los que tocan. Si un cuadro no lo pintas, no está.

## Sprites

| Función | Qué hace |
|---|---|
| `oam_index = oam_spr (x, y, tile, 0, oam_index);` | Un sprite de 8×8. El cuarto parámetro no hace nada: aquí no hay ni espejos ni paletas por sprite |
| `oam_index = oam_meta_spr (x, y, oam_index, dibujo);` | Un dibujo entero, de los que hace `smsgfx` |
| `oam_clear ();` | Ninguno |
| `oam_hide_rest (oam_index);` | «Hasta aquí». Sólo se enseñan los que van antes. El güego la llama cada cuadro, pero **en tus pantallas tienes que llamarla tú** |
| `oam_fix (oam_index);` | Los pintados hasta aquí no parpadean nunca. El motor la llama después de pintar al jugador |
| `oam_rotate (0);` | Apaga el parpadeo por turnos. Con `1`, se enciende. Por defecto, encendido |
| `spr_stream (dibujo);` | Trae a la VRAM un dibujo `STREAM` antes de pintarlo. Capítulo 15 |
| `scr_y (y)` | Convierte la Y de un bicho o del jugador en la de la pantalla: sin scroll le quita los 16 de más, y con scroll hace la cuenta entera. Úsala siempre para lo que esté en el mapa |

`oam_index` es el número de sprite multiplicado por 4. Es la herencia de la NES, y da igual mientras hagas siempre `oam_index = …`.

Sólo se ven **8 sprites por línea** y 64 en total. A partir de ahí se turnan, y parpadean.

Una estrella que da vueltas alrededor de Lala, en `extra_routines.h`:

```c
oam_index = oam_meta_spr (
	prx - 4, scr_y (pry - 32 + ((frame_counter >> 2) & 7)),
	oam_index,
	spr_hs [1]
);
```

## Colores

| Función | Qué hace |
|---|---|
| `pal_bg (paleta);` `pal_spr (paleta);` | Los 16 colores del fondo. Los 16 de los sprites |
| `pal_all (paleta);` | Los 32 de golpe, primero los del fondo |
| `pal_col (n, color);` | Uno. Del 0 al 15, fondo. Del 16 al 31, sprites |
| `pal_clear ();` | Todo a negro |
| `pal_bright (n);` | Brillo: 0 es negro, 4 es lo normal y 8 es blanco |
| `fade_out ();` `fade_in ();` | Fundidos. `fade_delay` son los cuadros por paso |

Un color es `rojo + verde × 4 + azul × 16`, con cada uno de 0 a 3. Blanco, `0x3f`.

## Sonido

| Función | Qué hace |
|---|---|
| `music_play (MUSIC_ALGO);` | Empieza una canción |
| `music_stop ();` | Silencio |
| `music_pause (1);` | Pausa. Con `0`, sigue |
| `sfx_play (SFX_ALGO, 0);` | Un efecto. El segundo número no hace nada, pero hay que ponerlo |

Las canciones y los efectos son recursos: los nombres salen de `res.lst` y `config.h`. Capítulo 8.

## Mandos

En el motor, `pad_read ();` ya se llama sola en cada cuadro y deja dos variables:

* `pad0`: lo que está apretado.
* `pad_this_frame`: lo que se **acaba** de apretar.

En tus pantallas, llámala tú antes de mirar.

| Constante | Botón |
|---|---|
| `PAD_A` | **Botón 2**: saltar |
| `PAD_B` | **Botón 1**: acción |
| `PAD_START` | El botón *Pause* de la consola |
| `PAD_UP`, `PAD_DOWN`, `PAD_LEFT`, `PAD_RIGHT` | La cruceta |
| `PAD_SELECT` | No existe. Nunca se enciende |

Se mira con `&`:

```c
if (pad_this_frame & PAD_B) sfx_play (SFX_USE, 0);
```

Las de bajo nivel son `pad_poll (n)`, que lee el mando 0 o el 1, `pad_trigger (n)`, que lee y te da sólo lo nuevo, y `pad_state (n)`, que repite lo de la última lectura. Si quieres un segundo jugador, es `pad_poll (1)`.

## Tiempo y azar

| Función | Qué hace |
|---|---|
| `ppu_waitnmi ();` | Espera al siguiente cuadro. Todo bucle tuyo necesita una dentro |
| `delay (n);` | Espera n cuadros, con todo parado |
| `ppu_system ()` | 0 si la consola es de 50 Hz. El motor ya lo guarda en `ntsc` |
| `rand8 ()`, `rand16 ()` | Un número al azar, de 0 a 255 o de 0 a 65535 |
| `set_rand (n);` | Fija el azar. Con la misma semilla salen siempre los mismos |

Para un número del 0 al 3, `rand8 () & 3`. Con potencias de dos es gratis. Con `%` es lentísimo.

## Escribir y dibujar en el fondo

Coordenadas en **caracteres**: 32 de ancho por 24 de alto.

| Función | Pantalla | Qué hace |
|---|---|---|
| `cls ();` | Apagada | Borra todo |
| `_x, _y` `pr_str (texto);` | Apagada | Escribe. Un `%` es salto de línea |
| `_x, _y, _t` `draw_tile ();` | Apagada | Un tile de 16×16 |
| `_x, _y` `gp_gen = texto; pr_ul_str ();` | Encendida | Escribe. Espera dos cuadros. Necesita `ENABLE_UL_PRINTER` |
| `_x, _y, _n` `p_t ();` | Encendida | Un número de dos cifras, de 0 a 99 |
| `_x, _y, _t` `update_list_tile ();` | Encendida | Un tile de 16×16, **sin tocar el mapa** |
| `gp_addr, _n` `ul_putc ();` | Encendida | Un carácter. Deja `gp_addr` en el siguiente |
| `clear_update_list ();` | | Olvida lo apuntado |

Si el compilador avisa con un `Converting type: char *`, no pasa nada. Para que se calle, pon el texto así: `pr_str ((unsigned char *) "HOLA");`.

La fuente tiene mayúsculas, números y signos: del código 32 al 95 del ASCII. Para `ul_putc`, el número de la letra es su código menos 32, y la dirección se saca con `NT_ADDR`:

```c
gp_addr = NT_ADDR (2, 22);
_n = 'L' - 32; ul_putc ();
_n = 'A' - 32; ul_putc ();
```

Si la fuente no empieza en el tile 0, sino en el 256, pon `ul_attr = 1`. Es lo que hacen Cheril y Espitene.

Todo esto escribe **en el fondo**, o sea, encima del mapa. Se queda ahí hasta que lo borres, y con scroll se va de paseo con el mapa. Por eso el marcador se hace con sprites.

## La VRAM a pelo

Con la pantalla apagada:

| Función | Qué hace |
|---|---|
| `vram_write (origen, dir, n);` | Copia n bytes a la VRAM |
| `vram_read (destino, dir, n);` | Y al revés |
| `vram_adr (dir);` | Elige dirección, para las dos siguientes |
| `vram_put (n);` | Escribe un byte, y avanza |
| `vram_fill (valor, n);` | Escribe n veces lo mismo |
| `unrle_vram (datos, dir);` | Descomprime un RLE |

Con la pantalla encendida, y durante el güego:

| Función | Qué hace |
|---|---|
| `vram_job (dir, origen, tiles);` | Copia tiles en el siguiente barrido. Hasta 4 encargos por cuadro. Los datos tienen que seguir ahí hasta entonces: cuando `hal_job_n` vuelve a 0, ya está |

El plano de la VRAM:

| Dirección | Qué hay |
|---|---|
| `0x0000` | Tiles 0 a 255. En la plantilla, el fondo |
| `0x2000` | Tiles 256 a 447. En la plantilla, los sprites |
| `0x3800` | El plano de la pantalla, a 2 bytes por carácter. `NT_ADDR (x, y)` da la dirección |
| `0x3f00` | La tabla de sprites. No la toques |

Cada tile son 32 bytes. El tile n está en `n * 32`.

Si quieres que los sprites usen los 256 primeros tiles y el fondo el resto, es `spr_tiles_at (0);` al arrancar, y `BGBASE 256` en el guion de `smsgfx`. Lo hacen Cheril y Espitene porque tienen muchos sprites.

Un charco que se anima cambiando sus tiles, dos veces por segundo y sin tocar el mapa:

```c
// agua_tiles: 2 dibujos de 4 tiles, en un .h. Van al tile 200
if (ticker == 0 || ticker == 25)
	vram_job (200 * 32, agua_tiles + (ticker ? 128 : 0), 4);
```

## Recursos y bancos

Un recurso es una línea de `res.lst`. Su número es `LIB_` y su nombre en mayúsculas. [Capítulo 14](./tutorial-cap14.md).

| Función | Qué hace |
|---|---|
| `lib_vram (LIB_X, dir);` | El recurso entero a la VRAM. Con la pantalla apagada |
| `lib_unrle_vram (LIB_X, dir);` | Igual, descomprimiendo |
| `lib_copy (LIB_X, destino);` | El recurso entero a la RAM |
| `bank_copy (banco, origen, destino, n);` | n bytes de un banco a la RAM |
| `lib_size (LIB_X)`, `lib_bank (LIB_X)`, `lib_addr (LIB_X)` | Cuánto mide, en qué banco está y en qué dirección |
| `lib_map (LIB_X)` | Pone su banco en la ventana y te da un puntero |
| `bankswitch (banco);` | Pone un banco en la ventana |

Las cuatro primeras dejan la ventana como estaba, y se pueden usar desde código `BANKED`. **`lib_map` y `bankswitch`, no.**

Si el recurso se sabe al compilar, hay constantes: `LIB_X_BANK`, `LIB_X_ADDR` y `LIB_X_SIZE`.

Leer el tercer byte de una tabla que está en un banco:

```c
bank_copy (LIB_TABLA_BANK, (const unsigned char *) LIB_TABLA_ADDR + 2, &rda, 1);
```

Para mandar código al banco 2:

```c
#include "engine/bank_code.h"
void mi_pantalla (void) BANKED {
	cls ();
}
#include "engine/bank_fixed.h"
```

## Encender y apagar la pantalla

| Función | Qué hace |
|---|---|
| `ppu_off ();` | Apaga. La música sigue |
| `ppu_on_all ();` | Enciende |
| `ppu_on_bg ();` `ppu_on_spr ();` | En la Master System, fondo y sprites van juntos: hacen lo mismo que `ppu_on_all` |

## Scroll y efectos de pantalla

| Función | Qué hace |
|---|---|
| `scroll (x, y);` | Desplaza toda la pantalla. Durante el güego la usa el motor. Es tuya en `pres.h` |
| `hal_split (línea, x);` | De esa línea para abajo, otro desplazamiento. Con `0` se apaga. [Capítulo 15](./tutorial-cap15.md#truco-5-partir-la-pantalla) |
| `hal_left_mask (1);` | Tapa los 8 píxeles de la izquierda |
| `hal_backdrop (n);` | El borde de la pantalla usa el color n de los sprites |

## El mapa

Coordenadas en **tiles**: de 0 a 15 y de 0 a 11.

| | |
|---|---|
| `QTILE (x, y)` | Qué tile hay |
| `ATTR (x, y)` | Qué comportamiento |
| `_x, _y, _t` `map_set ();` | Cambia un tile: el dibujo, el mapa y el comportamiento. No hagas más de dos por cuadro |
| `_x, _y` `breakable_break ();` | Le da un golpe al bloque, como si le hubieras disparado. Necesita `ENABLE_BREAKABLE` |
| `draw_scr ();` | Vuelve a pintar la pantalla entera. Con la pantalla apagada |

Los cambios de `map_set` duran **hasta que sales de la pantalla**. Para que una puerta siga abierta al volver, apúntate en una variable que la has abierto y ábrela otra vez en `map_renderer_customization.h`:

```c
// La puerta de la sala 7, en (12, 4), si ya está abierta
if (n_pant == 7 && puerta_abierta) map_buff [COORDS (12, 4)] = 0;
```

## Choques

| | |
|---|---|
| `collide ()` | ¿Se tocan el jugador y la caja de 16×16 que está en `_en_x`, `_en_y`? |
| `collide_in (x, y, ex, ey)` | ¿Está el punto dentro de la caja de 16×16 que empieza en (ex, ey)? |
| `cx1, cy1, cx2, cy2` `cm_two_points ();` | Deja en `at1` y `at2` el comportamiento de dos casillas. Aquí la Y lleva **una fila de más**: es `pry >> 4`, sin restar nada |
| `distance ()` | Distancia del jugador al punto `rdx`, `rdy`. A ojo, pero rápida. Sólo está si hay cocos o fantasmas que persiguen |
| `IF_PLAYER_TOUCHES (x, y)` | Un `if` hecho: el jugador toca el tile (x, y) |

```c
IF_PLAYER_TOUCHES (4, 10) {
	sfx_play (SFX_USE, 0);
}
```

**Sobre los 16 píxeles.** La Y del jugador y la de los enemigos valen 16 en la fila de arriba. La de los tiles, 0. Así que `fila = (pry - 16) >> 4`. Y al pintar, `scr_y (pry)`, que los quita. Para pintar algo en la fila f del mapa, `scr_y ((f << 4) + 16)`.

## El jugador

| | |
|---|---|
| `jump_start ();` | Salta. Sólo en vista lateral |
| `pkill = 1;` | Se muere, con todo lo que eso tenga en tu `config.h` |
| `player_stop ();` | Se queda clavado: velocidad a cero |
| `player_to_pixels ();` | Calcula `prx`, `pry` a partir de `px`, `py` |
| `player_render ();` | Lo pinta. Sólo si te haces un bucle tú |

Para ponerlo en otro sitio hay que cambiar las dos parejas:

```c
prx = 32; pry = 64;
px = prx << FIXBITS; py = pry << FIXBITS;
player_stop ();
```

Y para teletransportarlo a otra pantalla, además, `n_pant = 12;`.

## Los enemigos

Hay tres por pantalla, del 0 al 2. Con scroll, seis, porque hay dos salas cargadas.

| | |
|---|---|
| `EN_T (n)` | Tipo. A 0, no hay |
| `EN_X (n)`, `EN_Y (n)` | Posición |
| `EN_X1 (n)`, `EN_Y1 (n)`, `EN_X2 (n)`, `EN_Y2 (n)` | Su paseo |
| `EN_MX (n)`, `EN_MY (n)` | Velocidad |
| `EN_CT (n)`, `EN_STATE (n)`, `EN_FACING (n)`, `EN_S (n)` | Contador, estado, hacia dónde mira (0 derecha, 4 izquierda) y su primer dibujo |
| `en_life [n]` | Vida. Sólo cuenta con `NEEDS_LIFE_GAUGE_LOGIC` |
| `en_flags [n]` | Si no es 0, está muerto o en algo raro |
| `en_cttouched [n]` | Cuadros que le quedan de explosión |

**Dentro** de un gancho del bucle de enemigos (`enems_custom.h`, `on_player_hit.h`, `on_enems_killed.h`), el enemigo que toca está en `_en_t`, `_en_x`, `_en_y`… y su número en `gpit`. Cambia ésas, porque al terminar se copian encima de las otras. **Fuera**, usa las macros.

| | |
|---|---|
| `enems_hit ();` | Le da un golpe al enemigo que toca. Sólo dentro del bucle, y sólo si los enemigos pueden morir |
| `enems_load ();` | Vuelve a cargar los de la pantalla |

Contar los bichos que quedan en la pantalla:

```c
rda = 0;
for (gpit = 0; gpit < 3; ++ gpit) if (EN_T (gpit) && en_flags [gpit] == 0) ++ rda;
```

## Tiros

| | |
|---|---|
| `fire_bullet ();` | Lala dispara, hacia donde mire. Necesita `PLAYER_CAN_FIRE` |
| `rdx, rdy` `cocos_shoot_aimed ();` | Un tiro enemigo desde ahí, hacia Lala |
| `rdx, rdy, rda` `cocos_shoot_linear ();` | Un tiro enemigo en línea recta. `rda`: 0 izquierda, 1 arriba, 2 derecha, 3 abajo |

Las dos últimas existen sólo si hay algún enemigo que las use, como las torretas o los monococos. Si quieres tiros tuyos y no tienes ninguno de ésos, enciende en `config.h` `ENABLE_COCOS` y además `COCOS_ENABLE_AIMED` o `COCOS_ENABLE_LINEAR`, según la que uses. Las dos últimas no están en la plantilla: añádelas. No pasa nada por pedir demasiados: si no hay hueco, no sale.

Una lluvia de bolas en la sala 3, una por segundo:

```c
if (n_pant == 3 && ticker == 0) {
	rdx = rand8 () & 0xf0; rdy = 16; rda = 3;
	cocos_shoot_linear ();
}
```

## Marcador, cajas y pantallas

| | |
|---|---|
| `hud_show (icono, n);` | Enseña un icono y un número de 0 a 99 durante un rato. Los iconos son `HUD_TILE_LIFE`, `HUD_TILE_KEYS`, `HUD_TILE_OBJECTS`, `HUD_TILE_AMMO` o el tile que quieras |
| `gp_gen = texto; textbox_do ();` | Una caja. Para el güego hasta que se aprieta un botón. Necesita `ENABLE_TEXT_BOX`. Con retratos, `rdd` es cuál |
| `textbox_dialogue_do (a, b);` | Las frases de la a a la b de `dialogues.h`. Necesita `TEXT_BOX_DIALOGUES` |
| `pres (PRES_ALGO);` | Tus pantallas. Capítulo 7 |
| `draw_game_frame ();` | Prepara la pantalla al empezar el nivel. Está en `my/game_frame.h` |

## Macros

| | |
|---|---|
| `COORDS (x, y)` | El índice de una casilla en `map_buff` y `map_attr` |
| `ABS (n)`, `MIN (a, b)`, `MAX (a, b)` | Lo de siempre |
| `ADD_SIGN (a, v)` | `v` con el signo de `a`. Si `a` es 0, 0 |
| `ADD_SIGN2 (a, b, v)` | `v` si a > b, `-v` si a < b, 0 si son iguales. Para ir de `b` hacia `a` |
| `DELTA (a, b)` | La distancia entre dos números sin signo |
| `ROUGHLY_EQUAL (a, b, n)` | ¿Se parecen, con menos de n de diferencia? |
| `saturate (v, max)` | Recorta v entre `-max` y `max`. Ésta es una función |
| `FIXBITS` | 6. Las posiciones finas van en 64avos de píxel |
| `NT_ADDR (x, y)` | Dirección de un carácter de la pantalla |
| `memfill (donde, valor, n);` | Rellena memoria. También es una función |

## Si vienes de la NES

Si ya conoces **neslib** o **AGNES** en la NES, esto es lo que cambia:

* **Los colores** son `0bBBGGRR`. Nada de `0x0f`.
* **Las direcciones de VRAM** son otras: la pantalla está en `0x3800`, y cada carácter son **2 bytes**. Usa `NT_ADDR`.
* **No hay tabla de atributos.** Cada carácter lleva lo suyo.
* **No hay espejos** de sprites. Hay que tener los dibujos a los dos lados, y `smsgfx` los fabrica.
* **Los metasprites** son de 3 bytes por trozo, sin atributo, y acaban en `0x80`.
* **La *update list*** usa 4 bytes por carácter.
* `vram_inc`, `bank_bg`, `bank_spr`, `oam_size` y `split` existen y no hacen nada.
* **No hay *Select*.** *Start* es el botón *Pause*, que está en la consola y no en el mando.
* **No hay página cero** ni falta que hace.

[Índice](./README.md) · [Los ganchos](./ganchos.md) · [`config.h`](./config.md) · [Las herramientas](./herramientas.md)
