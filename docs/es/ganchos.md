# Los ganchos de `my/`

Referencia de los 31 archivos de `dev/my/`. Para aprender a usarlos, mejor el [capítulo 9](./tutorial-cap09.md).

Salvo que se diga otra cosa, son **trozos de código que se pegan dentro de una función del motor**: se escriben sin función alrededor.

## Antes de empezar

| Archivo | Qué es |
|---|---|
| `extra_vars.h` | Declara aquí tus variables. Va fuera de las funciones |
| `extra_modules.h` | Escribe aquí tus funciones, o incluye tus archivos. Va fuera de las funciones, antes del jugador y los enemigos |
| `extra_inits.h` | Al empezar cada nivel, con la pantalla apagada y todo lo del motor ya inicializado |
| `interactives_setup.h` | Al empezar cada nivel, justo después. Para dar valor a las `flags` de los interactivos. Necesita `ENABLE_INTERACTIVES` |

## En cada cuadro, en este orden

Los marcados con **P** también se ejecutan con el güego en pausa. En las consolas de 60 Hz, esos van a 60 por segundo, y los demás a 50.

| Archivo | | Qué tienes a mano |
|---|---|---|
| `extra_hud_update.h` | P | Se acaba de pintar el marcador. Pinta con `oam_spr` y `oam_meta_spr`, y guarda siempre el resultado en `oam_index` |
| `player_kill_custom.h` | P | Sólo si `pkill` y con `KILL_PLAYER_CUSTOM`. Sustituye **del todo** a la muerte normal: tienes que poner `pkill = 0`, restar la vida y decidir si `game_over = 1` |
| `custom_flickscreen.h` | P | Antes de mirar si se cambia de pantalla. Con `flick_override = 1` el motor no cambia, y decides tú |
| `effects.h` | P | Justo antes de esperar al barrido. Sitio para ciclos de paleta (`pal_col`), destellos (`pal_bright`) y partir la pantalla (`hal_split`) |
| `player_frame_selector.h` | | Al terminar de mover al jugador. Tiene que dejar en `psprid` un índice de `spr_player` |
| `player_move_custom.h` | | El jugador ya se ha movido (`prx`, `pry`) y aún no se ha dibujado |
| `extra_checks.h` | | Antes de comprobar si se gana. Con `WIN_LEVEL_CUSTOM`, pon aquí `win_level` |
| `extra_routines.h` | | Lo último del cuadro, con todo movido y pintado. Para tus propios sprites |

## Al cambiar de pantalla

| Archivo | Cuándo |
|---|---|
| `map_renderer_customization.h` | El mapa está en `map_buff` (192 tiles) y **todavía no se ha dibujado**. Cambia lo que quieras. Necesita `MAP_RENDERER_COMPLEX` |
| `on_entering_screen.h` | Ya está dibujada y cargada, pero a oscuras: el fundido viene después. No saques aquí cajas de texto, que no se verían |

En las versiones con scroll, `map_renderer_customization.h` se ejecuta para **cada sala que entra en la ventana**, aunque el jugador no esté en ella. Mira `n_pant`, que ahí es la sala que se está montando.

## Cuando pasa algo

| Archivo | Cuándo | Variables |
|---|---|---|
| `on_player_hit.h` | Un enemigo toca al jugador | `gpit` y `_en_*` son el enemigo. `en_sg_2` a 0: el jugador se libra. `en_sg_1` a 1: el enemigo se lleva un golpe (si los enemigos pueden morir) |
| `on_player_spike.h` | Pincha con un tile que mata | `en_sg_2` a 0: se libra |
| `on_player_coco.h` | Le da un tiro enemigo | `en_sg_2` a 0: se libra |
| `enems_custom.h` | Por cada enemigo vivo, antes de moverse | `gpit` y `_en_*` |
| `on_enems_killed.h` | Un enemigo acaba de morir | `gpit`, `_en_t` |
| `extra_hotspots.h` | Se toca un hotspot de un tipo que el motor no conoce | Escribe un `case`. `rda` es el efecto que suena. Con `rda` a 0, el hotspot no se gasta |
| `on_object_got.h` | Cambia el objeto que se lleva | `pinv`, y `opinv` el de antes. Necesita `ENABLE_EASY_OBJECTS` o `ENABLE_ONLY_ONE_OBJECT` |
| `on_object_used.h` | Se usa un objeto en su sitio | `rda` el objeto, `rdb` el hotspot. Necesita `ENABLE_EASY_OBJECTS` |
| `on_interactive.h` | Se toca un interactivo | `rdc` dice cuál. Necesita `ENABLE_INTERACTIVES` |
| `on_tile_got.h` | Se coge un tile de comportamiento 34 | `cx1`, `cy1`. Necesita `ENABLE_TILE_GET` |
| `on_tile_break.h` | Se rompe un bloque | `_x`, `_y`. No los cambies. Necesita `ENABLE_BREAKABLE` |
| `on_tile_pushed.h` | Se empuja una caja | Va de `x0`, `y0` a `x1`, `y1`. Necesita `PLAYER_PUSH_BOXES` |
| `on_timer_tick.h` | Pasa un segundo | `timer`, y `timer_zero` si ha llegado a cero. Necesita `ENABLE_TIMER` |
| `custom_center_detections.h` | En cada cuadro | `at1` es el comportamiento del tile que hay en el centro del jugador. Necesita `CUSTOM_CENTER_DETECTIONS` |

## Estos son otra cosa

| Archivo | Qué es |
|---|---|
| `pres.h` | La función `pres (cuál)`: título, nivel, fin. Capítulo 7 |
| `game_frame.h` | La función `draw_game_frame ()`, que deja la pantalla lista al empezar el nivel |
| `extern.h` | La función `do_extern_action (n)`, para el *scripting* y los enemigos compilados |
| `chac_chacs_config.h` | No está en la plantilla. Con `USE_CUSTOM_CHAC_CHAC`, la animación de tus cuchillas |

## Las variables

### Del jugador

| Variable | Qué es |
|---|---|
| `prx`, `pry` | Posición en píxeles. `pry` vale 16 en la fila de arriba |
| `px`, `py` | Lo mismo en 64avos. Si mueves al jugador, cambia **las dos**: `prx = 100; px = prx << FIXBITS;` |
| `pvx`, `pvy` | Velocidad, en 64avos por cuadro. Negativa a la izquierda y hacia arriba |
| `pfacing` | Hacia dónde mira: `CELL_FACING_RIGHT` o `CELL_FACING_LEFT` |
| `ppossee`, `pgotten` | Pisa suelo. Va en una plataforma |
| `pj` | Está saltando |
| `plife`, `pobjs`, `pkeys`, `pammo`, `pkilled` | Vida, objetos, llaves, balas y enemigos eliminados |
| `pflickering` | Cuadros que le quedan de invulnerable |
| `pinv` | Objeto que lleva |
| `pkill` | Ponlo a 1 para matarlo |
| `vertical_engine_type` | `ENGINE_TYPE_JUMP`, `ENGINE_TYPE_JET_PAC`, `ENGINE_TYPE_SWIM` o `ENGINE_TYPE_AUTO_JUMP`. El que pongas tiene que estar encendido en `config.h` |

### Del güego

| Variable | Qué es |
|---|---|
| `n_pant`, `on_pant` | Pantalla actual y la del cuadro anterior. Cambia `n_pant` para teletransportar |
| `level` | Nivel, desde 0 |
| `win_level`, `game_over`, `level_reset` | A 1: ganar (con `WIN_LEVEL_CUSTOM`), perder, o empezar el nivel otra vez |
| `pad0`, `pad_this_frame` | Lo que está apretado, y lo que se acaba de apretar |
| `a_button`, `b_button` | Se acaba de apretar el botón 2 (saltar) o el 1 (acción) |
| `frame_counter`, `real_frame_counter` | Cuadros de güego (50 por segundo) y cuadros de la consola (50 o 60) |
| `half_life` | Alterna 0 y 1 en cada cuadro |
| `paused`, `ntsc` | Está en pausa. Es una consola de 60 Hz |
| `timer`, `timer_on`, `timer_zero` | El reloj |
| `flags []` | `MAX_FLAGS` variables para lo que quieras, compartidas con el *scripting* |

### Del mapa

| | |
|---|---|
| `map_buff [COORDS (x, y)]` | Tile en esa casilla. `QTILE (x, y)` es lo mismo, más corto |
| `map_attr [COORDS (x, y)]` | Comportamiento. `ATTR (x, y)` es lo mismo |
| `hrt`, `hrx`, `hry` | Tipo y posición del hotspot de la pantalla. `hrt` a 0: no hay |
| `ht []`, `hact []` | Tipo de hotspot en cada pantalla, y si sigue ahí |

Las casillas van de 0 a 15 y de 0 a 11.

### Del enemigo que toca

En `enems_custom.h`, `on_player_hit.h` y `on_enems_killed.h`:

| Variable | Qué es |
|---|---|
| `gpit` | Cuál es: 0, 1 o 2 (hasta 5 con scroll) |
| `_en_t` | El tipo |
| `_en_x`, `_en_y` | Posición |
| `_en_x1`, `_en_y1`, `_en_x2`, `_en_y2` | Los límites de su paseo |
| `_en_mx`, `_en_my` | Velocidad, con signo |
| `_en_ct`, `_en_state` | Contador y estado. Cada tipo los usa a su manera |
| `en_status [gpit]` | En los que patrullan, 1 es «ve a media velocidad» |

Desde otro gancho, los enemigos se miran con `EN_T (n)`, `EN_X (n)`, `EN_Y (n)`, `EN_MX (n)` y compañía.

### De usar y tirar

`rda`, `rdb`, `rdc`, `rdd`, `rdm`, `rdt`, `rdx`, `rdy` (de 0 a 255), `rds16` (con signo, de 16 bits) y los contadores `gpit`, `gpjt`. El motor las pisa continuamente, así que no guardes nada en ellas de un gancho a otro. Y **no toques `gpit`** en los ganchos de enemigos.

## Las funciones que más se usan

| | |
|---|---|
| `_x = 4; _y = 3; _t = 1; map_set ();` | Cambia un tile de la pantalla: dibujo, mapa y comportamiento. En casillas. Uno o dos por cuadro |
| `oam_index = oam_spr (x, y, tile, 0, oam_index);` | Pinta un sprite de 8×8 |
| `oam_index = oam_meta_spr (x, y, oam_index, dibujo);` | Pinta un dibujo entero. Para algo del mapa, réstale 16 a la Y |
| `sfx_play (SFX_ALGO, 0);` | Un efecto |
| `music_play (MUSIC_ALGO);` `music_stop ();` | Música |
| `hud_show (HUD_TILE_LIFE, 12);` | Enseña un icono y un número en el marcador |
| `pal_col (color, valor);` | Cambia un color. De 0 a 15, el fondo. De 16 a 31, los sprites |
| `pal_bright (n);` | Brillo: de 0 (negro) a 8 (blanco). 4 es lo normal |
| `rand8 ()` | Un número al azar, de 0 a 255 |
| `jump_start ();` | Haz que salte |
| `collide_in (x, y, ex, ey)` | ¿Está el punto dentro de la caja de 16×16 que empieza en `ex`, `ey`? |
| `gp_gen = texto; textbox_do ();` | Una caja de texto. Capítulo 7 |
| `delay (n);` | Para todo durante `n` cuadros |

Todas las funciones están en [la API](./api.md).

[Índice](./README.md)
