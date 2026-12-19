# Manual de `config.h`

Todas las directivas, una por una. Si es la primera vez que abres `config.h`, empieza por el [capítulo 6](./tutorial-cap06.md).

**Cómo leerlo.** 🔘 es un interruptor: con `//` delante está apagado. Las demás llevan un valor. Entre paréntesis va lo que trae la plantilla. «Necesita» significa que, si no, no compila o no hace nada.

Las velocidades van en **64avos de píxel por cuadro**: 64 son 50 píxeles por segundo. Los tiempos, en **cuadros**: 50 son un segundo.

Contenido: [General](#general) · [Colisiones](#colisiones) · [Cajas, llaves y muerte](#cajas-llaves-y-muerte) · [Tiles especiales](#tiles-especiales) · [Extras](#extras) · [Enemigos](#enemigos) · [Objetos](#llevar-objetos) · [Puños y tiros](#puños-y-tiros) · [*Scripting*](#scripting-e-interactivos) · [Vista y movimiento](#vista-y-movimiento) · [Marcador](#marcador-y-textos) · [Valores de movimiento](#valores-de-movimiento) · [Celdas](#celdas) · [Música y efectos](#música-y-efectos) · [Velocidad](#para-ir-más-rápido) · [De la NES](#recuerdos-de-la-nes)

## General

| Directiva | Qué hace |
|---|---|
| `MAP_W`, `MAP_H` | Tamaño del mapa en pantallas. En la plantilla salen del `.apor`. Con varios niveles, pon los del mapa con más pantallas |
| `MAP_SIZE` | `MAP_W*MAP_H`. No se toca |
| `PLAYER_LIFE` (5) | Vida inicial. Se muere al recibir un golpe **con la vida a 0** |
| `PLAYER_REFILL` (1) | Vida que da una recarga |
| `LIMIT_LIFE` 🔘 | No está en la plantilla: añádela. Las recargas no pasan de `PLAYER_LIFE` |
| `MULTI_LEVEL` 🔘 (encendida) | Los datos salen de `assets/levelset.h`, por nivel. Déjala encendida aunque sólo haya uno |
| `MAX_LEVELS` (1) | Cuántos niveles hay |
| `MAX_FLAGS` (2) | Cuántas `flags` hay. Un byte de RAM cada una |
| `SCR_INI`, `PLAYER_INI_X`, `PLAYER_INI_Y` | Pantalla y casilla de inicio. La Y empieza en 1. Con `MULTI_LEVEL` salen de `l_scr_ini`, `l_ini_x` y `l_ini_y` |
| `ENABLE_CHEAT` 🔘 (encendida) | Arriba + botón 1 + botón 2 se salta el nivel. Apágala al publicar, si quieres |
| `DEBUG_LEVEL`… | Están en `game.c` y no se usan. Para probar, `-DTEST_SCR_INI` |

### Para ganar

Se usa la primera encendida, en este orden:

| Directiva | Se gana cuando… |
|---|---|
| `WIN_LEVEL_CUSTOM` 🔘 | Tu código pone `win_level` a 1 |
| (`ACTIVATE_SCRIPTING`) | El *script* hace `WIN` |
| `PLAYER_MAX_OBJECTS` | Se llevan **exactamente** esos objetos |
| `SCR_END`, `PLAYER_END_X`, `PLAYER_END_Y` | Se llega a esa pantalla y casilla. La Y empieza en 1 |

### Tipos de hotspot

| Directiva | Qué es |
|---|---|
| `HOTSPOT_TYPE_OBJECT` (1) | Objeto |
| `HOTSPOT_TYPE_KEYS` (2) | Llave |
| `HOTSPOT_TYPE_REFILL` (3) | Recarga de vida |
| `HOTSPOT_TYPE_AMMO` | Balas. Necesita `MAX_AMMO` |
| `HOTSPOT_TYPE_TIME` | Tiempo. Necesita `ENABLE_TIMER` |
| `HOTSPOT_TYPE_RESONATOR`, `HOTSPOT_TYPE_RESONATOR_ON` | Resonador, y el dibujo que tiene cuando está en marcha. Necesitan `ENABLE_RESONATORS` |
| `HOTSPOT_TYPE_STAR` | No está en la plantilla. Un segundo coleccionable, que se cuenta en `pstars` |

### Formato del mapa

Sólo **uno** encendido. En la Master System hay sitio de sobra, así que el bueno es el que viene.

| Directiva | Qué es |
|---|---|
| `MAP_FORMAT_RAW_CHRROM` 🔘 (encendida) | Sin comprimir: 192 bytes por pantalla, hasta 85 pantallas distintas por banco. Es el que hace `rawmapchrrom` |
| `MAP_FORMAT_PACKED`, `MAP_FORMAT_RLE16`, `MAP_FORMAT_RLE44`, `MAP_FORMAT_RLE53` 🔘 | Comprimidos de la NES, con 16 o 32 tiles y en los 32 KB fijos. Necesitan sus conversores y apagar el de arriba |
| `MAP_FORMAT_RLE44_CHRROM`, `MAP_FORMAT_RLE53_CHRROM` 🔘 | Comprimidos, en los bancos de datos |
| `MAP_WITH_DECORATIONS` 🔘 | Tiles sueltos por encima, para los formatos de 16 tiles. Necesita `l_decos` en `levelset.h` |
| `MAP_RENDERER_COMPLEX` 🔘 (encendida) | Monta la pantalla en memoria antes de dibujarla. Necesario para `map_renderer_customization.h` y para los formatos `CHRROM` |

### Scroll

`MAP_SCROLL_SECTIONS` la pone `build.bat scroll`, no `config.h`: [capítulo 12](./tutorial-cap12.md). `MAP_SCROLL_VERTICAL` es todo el mapa en una sola sección vertical, y el mapa tiene que medir una pantalla de ancho.

| Directiva | Qué hace |
|---|---|
| `SCROLL_ZONE_LEFT`, `SCROLL_ZONE_RIGHT` (96, 144) | No están en la plantilla. Entre esas X, la cámara horizontal no se mueve |
| `SCROLL_ZONE_TOP`, `SCROLL_ZONE_BOTTOM` (64, 104) | No están en la plantilla. Lo mismo con la Y, en vertical |
| `SCROLL_MAX_SPEED` (3) | No está en la plantilla. Píxeles por cuadro que corre la cámara como mucho |

### Gráficos y bancos, para güegos grandes

| Directiva | Qué hace |
|---|---|
| `LEVEL_GFX_SETS` 🔘 | Cada nivel carga su tileset y sus sprites. Necesita `LEVEL_BG_VRAM` y `LEVEL_SPR_VRAM` (dónde van) y `l_bg_tiles` y `l_spr_set` en `levelset.h`. Capítulo 14 |
| `LEVEL_TMAPS_RAM` | Los metatiles están en un banco y se copian a RAM. El valor es el tamaño: 8 bytes por tile |
| `SPR_STREAM_RES` | El protagonista se copia a la VRAM según se dibuja. Necesita `SPR_STREAM_BUF` (tamaño de un dibujo) y `SPR_STREAM_VRAM`. Capítulo 15 |
| `CODE_BANK` (2) 🔘 | Parte del motor va a un banco y deja sitio en los 32 KB. Necesita `@codebank 2 N` en `res.lst`, que reserva N bytes. Capítulo 14 |
| `TEXTS_BANK` 🔘 | Los textos de las cajas van en un banco |

## Colisiones

El protagonista mide **8×16** para el motor, centrado abajo, se dibuje como se dibuje.

| Directiva | Qué hace |
|---|---|
| `PLAYER_COLLISION_VSTRETCH_BG` (−4) | Cuánto crece por la cabeza contra el **escenario**. Negativo, encoge |
| `PLAYER_COLLISION_VSTRETCH_FG` (4) | Lo mismo contra los **enemigos** |
| `ENEMS_COLLISION_VSTRETCH_FG` (0) | Cuánto crecen los enemigos. Pon 8 si miden 32 de alto |
| `SMALL_COLLISION`, `TALL_COLLISION` 🔘 | No están en la plantilla. A qué altura se queda uno al pisar a un enemigo: 14 o 24 píxeles por encima, en vez de 12 |

## Cajas, llaves y muerte

| Directiva | Qué hace |
|---|---|
| `PLAYER_PUSH_BOXES` 🔘 | El tile 14, con comportamiento 11, se empuja |
| `FIRE_TO_PUSH` 🔘 | Sólo si aprietas el botón 1 |
| `FIRE_TO_PUSH_HELD` 🔘 | No está en la plantilla. Con `FIRE_TO_PUSH`, vale con tenerlo apretado |
| `ENABLE_PUSHED_SCRIPT` 🔘 | Al empujar, ejecuta el *script*. Deja lo ocurrido en las `flags` `PUSHED_TILE_FLAG`, `PUSHED_TO_X_FLAG` y `PUSHED_TO_Y_FLAG` |
| `DEACTIVATE_KEYS` 🔘 | Sin llaves ni cerrojos |
| `DEACTIVATE_OBJECTS` 🔘 | Sin objetos |
| `DIE_AND_RESPAWN` 🔘 (encendida) | Al recibir un golpe se vuelve al último sitio seguro desde el que se saltó |
| `DIE_AND_REENTER` 🔘 | Y además se recarga la pantalla |
| `DIE_AND_REINIT` 🔘 | O se empieza el nivel de nuevo, conservando la vida que quede. Necesita `DIE_AND_RESPAWN` |
| `PLAYER_FLICKERS` (100) | Cuadros de invulnerabilidad |
| `PLAYER_BOUNCES` (16) 🔘 | Sale rebotado y no le pueden dar durante esos cuadros. Para usar **sin** `DIE_AND_RESPAWN` |
| `KILL_PLAYER_CUSTOM` 🔘 | Lo que pasa al recibir un golpe lo escribes tú, en `my/player_kill_custom.h`. Si está vacío, no pasa nada bueno |
| `WALLS_STOP_ENEMIES` 🔘 | Los enemigos chocan con el escenario |
| `NO_V_BOOST_WHEN_FLICK` 🔘 | Al pasar a la pantalla de arriba no se da el empujoncito de cortesía |

## Tiles especiales

Cada uno funciona con un **comportamiento**, que se pone en el Aportador.

| Directiva | Comp. | Qué hace |
|---|---|---|
| (siempre) | 1, 4, 8, 10 | Mata, plataforma, sólido, cerrojo |
| `ENABLE_QUICKSANDS` 🔘 | 2 | Arenas movedizas. Se hunde a `PLAYER_VY_SINKING` |
| `ENABLE_BREAKABLE` 🔘 | 24 | Se rompe a tiros, golpes o pisotones |
| `ENABLE_LADDERS` 🔘 | 32 | Escaleras. Suben a `PLAYER_VY_LADDERS` |
| `ENABLE_TILE_GET` 🔘 | 34 | Se coge al pasar, como las monedas. Avisa en `my/on_tile_got.h` |
| `ENABLE_CONVEYORS` 🔘 | 40, 41 | Cinta a la izquierda, a la derecha. Van a `PLAYER_VX_CONVEYORS` |
| `ENABLE_SLIPPERY` 🔘 | 68, 72 | Hielo, en plataforma o en suelo. Usa `PLAYER_AX_ICE` y `PLAYER_RX_ICE` |
| `ENABLE_TRAMPOLINES` 🔘 | 74 | Trampolín |
| `NO_HORIZONTAL_EVIL_TILE` 🔘 | 1 | Pinchan, pero no te quedas clavado al tocarlos de lado |
| `CUSTOM_CENTER_DETECTIONS` 🔘 | — | Para inventarte los tuyos en `my/custom_center_detections.h` |

De los bloques que se rompen:

| Directiva | Qué hace |
|---|---|
| `BREAKABLE_LIFE` (2) | Golpes que aguantan |
| `BREAKABLE_ANIM` 🔘 (encendida) | Se ve cómo se rompen |
| `BREAKABLE_BREAKING` (8), `BREAKABLE_ERASE` (0) | Tile mientras se rompe, y el que queda |
| `BREAKABLE_MAX` (4), `BREAKABLE_MAX_FRAMES` (8) | Cuántos a la vez y cuánto tardan |
| `BREAKABLE_WALKABLE` 🔘 | Se rompen al pisarlos |
| `PERSISTENT_BREAKABLE` 🔘 | No está en la plantilla. Se quedan rotos. Necesita `PERSISTENT_TILE_GET` |

`PERSISTENT_TILE_GET` 🔘 recuerda los tiles cogidos en cada pantalla. Sin scroll gasta **24 bytes de VRAM por pantalla** a partir de `MAP_CLEAR_LIST_ADDRESS`, que tiene que apuntar a un sitio **libre**, y vale para mapas de hasta 32 pantallas. El de la plantilla (`0x3400`) está detrás de los sprites: mientras lo uses, te quedan 160 patrones de sprites en vez de 192. Con scroll va en RAM y no hay que hacer nada.

## Extras

### Hélices

`ENABLE_PROPELLERS` 🔘: un tile que sopla hacia arriba. Necesita cuatro patrones de 8×8 seguidos, dos dibujos de 16×8, declarados en `gfx.spt` como `CHARSET propellers`.

| Directiva | Qué hace |
|---|---|
| `PROPELLER_TILE` (24) | El tile de la hélice |
| `PROPELLERS_MAX` (6) | Máximo por pantalla. Respétalo, que no se comprueba |
| `PROPELLERS_MAX_LENGTH` (5) | Hasta cuántos tiles sopla. Apagada, hasta el techo |
| `PROPELLERS_BASE_PATTERN` | Primer patrón |
| `PROPELLERS_ON_BY_DEFAULT` 🔘 | Empiezan en marcha. Si no, enciéndelas con `propellers_on = 1` |

### Brillos, muelles y resonadores

| Directiva | Qué hace |
|---|---|
| `ENABLE_SHINES` 🔘 | Los tiles `SHINING_TILE` (23) echan destellos. Usa dos sprites desde `SHINES_BASE_PATTERN` |
| `SHINES_MAX` (8) | Máximo. Tiene que ser potencia de 2 |
| `ENABLE_SPRINGS` 🔘 | Al pisar `SPRING_TILE` (10) sale encima un `SPRING_SPIKE_TILE` (11) |
| `SPRINGS_NEED_POSSEE` 🔘 | Sólo si se pisa de verdad, y no al pasar por encima |
| `SPRINGS_ON_BY_DEFAULT` 🔘 | Empiezan activos. Si no, `springs_on = 1` |
| `ENABLE_RESONATORS` 🔘 | Hotspots que, al saltar encima, paran a los enemigos diez segundos. Necesita los dos tipos de hotspot |
| `RESONATOR_BASE_PATTERN` | Primer sprite de los números de la cuenta atrás |
| `RESONATOR_COUNTER_OFFS_X`, `RESONATOR_COUNTER_OFFS_Y` (4, 7) | Dónde sale la cuenta atrás |
| `RESONATOR_CHANGE_BG_PAL`, `RESONATOR_CHANGE_SPR_PAL` 🔘 | Paletas mientras dura |

### Teletransportes, avisos y la animación de usar

| Directiva | Qué hace |
|---|---|
| `ENABLE_SIMPLE_WARPERS` 🔘 | Enemigos de tipo `FF` que te llevan a otra pantalla. El atributo es la pantalla, y el final del paseo, la posición |
| `SIMPLE_WARPERS_BASE_SPRID` (0) | Su dibujo en `spr_enems` |
| `SIMPLE_WARPERS_FIRE_BUTTON` 🔘 (encendida) | Hay que apretar el botón 1 |
| `ENABLE_NO` 🔘 | Sale un «¡no!» sobre el protagonista cuando algo no se puede |
| `NO_METASPRITE`, `NO_OFFS_X`, `NO_OFFS_Y` | Su dibujo y dónde sale. **Cambia el dibujo**: `ssit_06` no existe en la plantilla |
| `ENABLE_USE_ANIM` 🔘 | Los objetos se cogen con el botón 1, con una animación |
| `USE_ANIM_MAX_FRAMES` (13), `USE_ANIM_INTERACT_ON` (7), `USE_ANIM_FRAMES_PER_STEP` (4) | Cuántos pasos tiene, en cuál se coge el objeto y cuánto dura cada uno |

### Reloj

| Directiva | Qué hace |
|---|---|
| `ENABLE_TIMER` 🔘 | Cuenta atrás en `timer`, de segundo en segundo. No se ve solo: [capítulo 9](./tutorial-cap09.md#1-contrarreloj) |
| `TIMER_INITIAL` (5) | Desde dónde |
| `TIMER_START_ON` 🔘 | Empieza en marcha. Si no, `timer_on = 1` |
| `TIMER_RESET_ON_ENTER` 🔘 (encendida) | Vuelve a empezar en cada pantalla |
| `TIMER_REFILL` (0) | Lo que da una recarga. 0 es «llénalo» |
| `TIMER_SOUND` (10) | Pita por debajo de ese número |
| `TIMER_TIME_FLAG`, `TIMER_ZERO_FLAG` | `flags` donde se apunta el tiempo y si ha llegado a cero |

## Enemigos

### Generales

| Directiva | Qué hace |
|---|---|
| `ENEMS_IN_CHRROM` 🔘 (encendida) | Los enemigos están en los bancos de datos. No la apagues |
| `ENEMS_LIFE_GAUGE` (1) | Golpes que aguantan |
| `NEEDS_LIFE_GAUGE_LOGIC` 🔘 | Lleva la cuenta de la vida de cada bicho. Se enciende sola cuando algún golpe no basta, y a mano si la vida se la pones tú en un gancho, como a los jefes |
| `ENEMS_FLICKER` 🔘 (encendida) | Al darles, parpadean. Si la apagas, sale una explosión, y hay que tener dibujada la celda `ENEMS_EXPLODING_CELL` |
| `ENEMS_FLICKER_ONLY_ON_DYING` 🔘 | Sólo parpadean en el último golpe |
| `ENEMS_EXPLODING_CELL` (43) | Celda de la explosión en `spr_enems`. La plantilla **no la tiene** |
| `ENEMS_EXPLODING_CELLS_HIDES` 🔘 | La explosión sustituye al enemigo, en vez de ir encima |
| `ENEMS_OCCLUDING_CELL` (42) | Celda que tapa el agujero del que salen sierras y saltarines |
| `ENEMS_ENABLE_DYING_FRAME` 🔘 | Usa la cuarta celda del enemigo al morir |
| `ENEMS_TOUCHED_FRAMES` (8) | Lo que dura el golpe |
| `ENEMS_TREMBLE` 🔘 | Tiemblan al darles |
| `ENEMS_INVINCIBILITY` (25) 🔘 | No se les puede dar otra vez en esos cuadros |
| `ENEMS_RECOIL_ON_HIT` (2) 🔘 | Retroceden a esos píxeles por cuadro |
| `ENEMS_RECOIL_OVER_BOUNDARIES` 🔘 | Aunque se salgan de su paseo |
| `ENEMS_CAN_RESPAWN` 🔘 | Reaparecen al rato si el atributo tiene algo en la cifra alta |
| `PERSISTENT_ENEMIES` 🔘 | Recuerdan dónde estaban al volver a la pantalla. 4 bytes de RAM por enemigo |
| `PERSISTENT_DEATHS` 🔘 | Los muertos siguen muertos. 1 byte por enemigo |
| `PERSISTENT_DEATHS_CUSTOM` 🔘 | No está en la plantilla. Decides tú cuáles, en `my/on_enems_killed.h` |
| `COUNT_KILLED_IN_FLAG` | No está en la plantilla. Los cuenta también en esa `flag` |
| `ENEMIES_SUFFER_ON_PLAYER_COLLISION` 🔘 | Si te tocan, les duele a los dos |

### Los tipos

El **tipo** y el **atributo** se ponen en el Aportador. La **base** es la primera celda en `spr_enems` (cada fila de la tabla son 8).

| Tipo | Directiva | Qué es | Atributo | Base |
|---|---|---|---|---|
| 1, 2, 3 | — | Patrullan | Velocidad: 1, 2 o 4 | 0, 8, 16 |
| 4 | — | Plataforma | Velocidad | 24 |
| 41 a 43 (hex) | `ENABLE_PUNCHIES` 🔘 | Patrullan y pegan | Velocidad | `PUNCHIES_BASE_SPRID` |
| 81 a 83 (hex) | `ENABLE_SHOOTIES` 🔘 | Patrullan y disparan | Velocidad | `SHOOTIES_BASE_SPRID` |
| 5 | `ENABLE_STEADY_SHOOTERS` 🔘 | Torreta. Dispara hacia el final de su paseo | Segundos entre tiros, menos uno | `STEADY_SHOOTERS_BASE_SPRID` |
| 6 | `ENABLE_FANTY` 🔘 | Te persigue volando, con inercia | — | `FANTY_BASE_SPRID` |
| 6 | `ENABLE_HOMING_FANTY` 🔘 | Te persigue sólo si te acercas | — | `FANTY_BASE_SPRID` |
| 6 | `ENABLE_TIMED_FANTY` 🔘 | Espera un rato y te persigue | — | `FANTY_BASE_SPRID` |
| 7 | `ENABLE_PURSUERS` 🔘 | Aparecen y te persiguen. Para vista genital | Distinto de 0: disparan | `TYPE_7_FIXED_SPRITE` (el tipo del que copian el dibujo) |
| 8 | `ENABLE_SAW` 🔘 | Sierra: sale, va, se esconde y vuelve | 0: asoma hacia arriba o la izquierda. 2: al revés | `SAW_BASE_SPRID` |
| 9 | `ENABLE_PEZONS` 🔘 | Saltan desde un agujero | Espera de más, de 8 en 8 cuadros | `PEZONS_BASE_SPRID` |
| A | `ENABLE_CHAC_CHAC` 🔘 | Cuchillas hechas con tiles | Espera, de 16 en 16 cuadros | (tiles) |
| B | `ENABLE_MONOCOCOS` 🔘 | Asoman, te disparan y se esconden | — | `MONOCOCO_BASE_SPRID` |
| C | `ENABLE_CATACROCKS` 🔘 | Piedras que caen y se rompen | Espera, de 32 en 32 cuadros | `CATACROCK_BASE_SPRID` |
| D | `ENABLE_BOIOIONG` 🔘 | Botan por toda la pantalla | Velocidad | `BOIOIONG_BASE_SPRID` |
| 14 (hex) | `ENABLE_COMPILED_ENEMS` 🔘 | Siguen un guion, como los jefes de Espitene | Qué guion | `COMPILED_ENEMS_BASE_SPRID` |

Sólo se puede encender **uno** de los tres fantys. Los güegos con más tipos necesitan más filas en `spr_enems`: si la base apunta fuera de la tabla, verás basura en pantalla.

### Sus valores

**Fantys.** `FANTY_A` (4) es la aceleración y `FANTY_MAXV` (48) la velocidad máxima.

| Directiva | Qué hace |
|---|---|
| `FANTY_WITH_FACING` 🔘 (encendida) | Tienen dibujo para cada lado |
| `FANTY_COLLIDES` 🔘 (encendida) | Chocan con el escenario |
| `FANTY_PRECALC` 🔘 (encendida) | Versión rápida. `FANTY_MAXV` + `FANTY_A` no puede pasar de 127 |
| `FANTY_KILLED_BY_TILE` 🔘 | Los pinchos los matan |
| `FANTY_LIFE_GAUGE` (5) 🔘 | Golpes que aguantan, si son distintos que los demás |
| `FANTY_FAST_ANIM` 🔘 | Cambian de dibujo en cada cuadro, para que parezcan transparentes |
| `FANTY_DISTANCE` (80), `FANTY_V_RETREAT` (16) | Los que sólo persiguen de cerca: a qué distancia, y a qué velocidad se vuelven |
| `FANTY_BASE_TIMER` (120) | Los que esperan: cuánto |

**Perseguidores, sierras, saltarines y piedras.**

| Directiva | Qué hace |
|---|---|
| `DEATH_COUNT_EXPRESSION` | Cuánto tardan en reaparecer los perseguidores |
| `PURSUERS_MAY_FIRE` 🔘 | Pueden disparar |
| `SAW_V_DISPL` (4), `SAW_EMERGING_STEPS` (10) | Sierra: velocidad, y píxeles que asoma |
| `PEZON_WAIT` (50), `PEZON_THRUST` (384) | Saltarines: espera y fuerza |
| `PEZON_G` (16), `PEZON_VY_FALLING_MAX` (256) | Gravedad y velocidad de caída |
| `CATACROCK_G` (16), `CATACROCK_MAX_V` (256), `CATACROCK_CROCK_FRAMES` (50) | Piedras: gravedad, velocidad máxima y cuánto se ven rotas |
| `BOIOIONG_G` (16), `BOIOIONG_VY_MAX` (256) | Botones: gravedad y velocidad máxima |
| `BOIOIONG_ACTIVE_BY_DEFAULT` 🔘 | Empiezan botando. Necesita `BOIOIONG_INITIAL_TIMER` (200), que es cuánto les dura. Si no, están dormidos hasta que tu código les ponga cuadros en `EN_CT (n)` |
| `BOIOIONG_AUTO_RESPAWN` 🔘 | Al acabárseles la cuerda, vuelven a empezar |

**Cuchillas.**

| Directiva | Qué hace |
|---|---|
| `CHAC_CHAC_BASE_TILE` (16) | Primero de sus 7 tiles |
| `CHAC_CHAC_IDLE_2`, `_3`, `_4` (16, 1, 50) | Cuánto dura cada paso |
| `CHAC_CHAC_FROM_MAP` 🔘 | Se ponen en el mapa, con los tiles `CHAC_CHAC_DETECT_TILE` (39) y los dos siguientes, que son tres esperas distintas. No gastan enemigos. No vale con scroll |
| `MAX_CHAC_CHACS` (4), `MAX_CHAC_CHACKS_QUEUED` (16) | Máximo por pantalla, y la potencia de 2 que llegue a cuatro veces eso |
| `CHAC_CHACS_CLEAR` 🔘 (encendida) | Limpia el hueco por el que bajan |
| `USE_CUSTOM_CHAC_CHAC` 🔘 | La animación la pones tú, en `my/chac_chacs_config.h` |

**Los que disparan o pegan.**

| Directiva | Qué hace |
|---|---|
| `MONOCOCO_TYPE_A` 🔘 | Aparecen parpadeando, sin dibujos aparte |
| `MONOCOCO_BASE_TIME_HIDDEN`, `_APPEARING`, `_ONBOARD` (150, 50, 50) | Cuánto tiempo escondidos, apareciendo y fuera |
| `MONOCOCO_FIRE_COCO_AT` | Cuándo disparan |
| `SHOOT_FREQ`, `PUNCH_FREQ` | La condición, en C, para disparar o pegar |
| `SHOOTIES_SHOOT_OFFS_X`, `_Y`; `PUNCHIES_PUNCH_OFFS_X`, `_Y` | De dónde sale el tiro o el puño |
| `STEADY_SHOOTER_KILLABLE` 🔘 | Las torretas se pueden romper |
| `STEADY_SHOOTER_COUNT` 🔘 | Y además cuentan como enemigos |
| `STEADY_SHOOTERS_HARMLESS` 🔘 (encendida) | Tocarlas no hace daño |
| `COMPILED_ENEMS_SHOOT` 🔘 | Los del guion pueden disparar. El guion va en `assets/compiled_enems.h` |

**Los tiros enemigos**, que se llaman cocos. `ENABLE_COCOS` 🔘 se enciende sola cuando hay un bicho que los usa. Si sólo los usas tú, enciéndela a mano, con `COCOS_ENABLE_AIMED` (para apuntar) o `COCOS_ENABLE_LINEAR` (en línea recta), que no están en la plantilla.

| Directiva | Qué hace |
|---|---|
| `COCOS_MAX` (4) | Cuántos a la vez |
| `COCO_V` (128) | Velocidad |
| `COCO_COLLIDES` 🔘 (encendida) | Los paran las paredes |
| `COCO_PATTERN` (12) | Su sprite |
| `COCO_FAIR_D` (32) | No te disparan si estás más cerca que eso |
| `COCOS_ROUGH_AIM` 🔘 | Puntería a ojo, más rápida. No vale con scroll |

## Llevar objetos

| Directiva | Qué hace |
|---|---|
| `ENABLE_ONLY_ONE_OBJECT` 🔘 | Sólo se puede llevar un objeto a la vez, en `pinv` |
| `ONLY_ONE_OBJECT_FLAG` | O en esa `flag` |
| `ENABLE_EASY_OBJECTS` 🔘 | Objetos distintos, que se cogen, se sueltan y **se usan en su sitio**, con el botón 1 |
| `HS_OBJ_EMPTY` (1) | Hotspot vacío, donde se puede soltar |
| `HS_OBJ_MIN`, `HS_OBJ_MAX` (6, 13) | Los tipos de hotspot que son objetos |
| `HS_USE_OFFS` (8) | El objeto N se usa en el hotspot N + 8 |
| `HS_TYPE_A` 🔘 | Los sitios de uso se ven como el hotspot vacío, en vez de con dibujo propio |
| `HS_FIX_ON_USE` 🔘 (encendida) | Al usarlo, el hotspot pasa a ser N + 16, y ya no se toca |

Todos necesitan su dibujo en `spr_hs`.

## Puños y tiros

| Directiva | Qué hace |
|---|---|
| `PLAYER_PUNCHES` 🔘 | Puñetazo con el botón 1, en el suelo |
| `PLAYER_KICKS` 🔘 | Patada con el botón 1, en el aire |
| `PLAYER_PUNCH_OFFS_X`, `_Y`; `PLAYER_KICK_OFFS_X`, `_Y` | Dónde golpean |
| `PLAYER_FROZEN_FRAMES` (16) | Se queda clavado al acertar. Da mucho gusto |
| `PLAYER_CAN_FIRE` 🔘 | Dispara con el botón 1 |
| `PLAYER_CAN_FIRE_8_WAY` 🔘 | También en diagonal |
| `MAX_BULLETS` (4) | Balas a la vez |
| `PLAYER_BULLET_SPEED` (4) | Píxeles por cuadro |
| `PLAYER_BULLET_X_OFFSET`, `PLAYER_BULLET_Y_OFFSET` (−4, 6) | De dónde salen |
| `PLAYER_BULLETS_MIN_KILLABLE` (3) 🔘 | Sólo matan a los enemigos de ese tipo o mayor |
| `BULLETS_DONT_KILL` 🔘 | No matan, pero molestan |
| `PLAYER_FIRE_RELOAD` (16) 🔘 | Espera entre disparos |
| `PLAYER_CHARGE_AND_FIRE` 🔘 | Se mantiene y se suelta. Necesita `PLAYER_CAN_FIRE` |
| `PLAYER_CHARGE_MIN`, `PLAYER_CHARGE_MAX` (8, 48) | Carga mínima y máxima. Se lleva en `pfiregauge` |
| `PLAYER_BULLET_LIFE` 🔘 | Cuadros que vive la bala. Puede ser `pfiregauge` |
| `PLAYER_BULLET_FLICKERS` (8) 🔘 | Parpadea antes de desaparecer |
| `MAX_AMMO` (99) 🔘 | Balas limitadas. Necesita `PLAYER_CAN_FIRE` y `HOTSPOT_TYPE_AMMO` |
| `AMMO_REFILL` (50), `INITIAL_AMMO` (0) 🔘 | Lo que da una recarga, y con cuántas se empieza (si no, al máximo) |
| `BULLET_PATTERN` (0) | Sprite de la bala |

## *Scripting* e interactivos

El *scripting* de **MK1** funciona, pero la plantilla no trae compilador de *scripts* montado. Salvo que portes un güego que ya lo use, los [ganchos](./ganchos.md) son mejor camino.

| Directiva | Qué hace |
|---|---|
| `ACTIVATE_SCRIPTING` 🔘 | Necesita `assets/mscnes.h`, que genera el compilador |
| `CLEAR_FLAGS` 🔘 | Pone las `flags` a cero en cada nivel |
| `ENABLE_EXTERN_CODE` 🔘 | `EXTERN n` llama a `my/extern.h` |
| `ENABLE_FIRE_ZONE` 🔘 | Zonas que disparan el *script* al pisarlas |
| `ENABLE_INTERACTIVES` 🔘 | Personajes y contenedores con los que se habla o se intercambia, con el botón 1. Necesita `assets/interactives.h`. Cheril tiene un buen ejemplo |
| `INTERACTIVES_MAX` (4) | Máximo por pantalla |
| `INTERACTIVES_ONLY_SPRITES` 🔘 (encendida) | Sólo personajes, sin contenedores |
| `FLAG_INVENTORY` (0) | La `flag` que guarda lo que llevas |

## Vista y movimiento

| Directiva | Qué hace |
|---|---|
| `PLAYER_TOP_DOWN` 🔘 | Vista genital. Cambia el protagonista entero: necesita sus celdas y su `player_frame_selector.h`. Capítulo 13 |
| `TOP_OVER_SIDE` 🔘 | En esa vista, si vas en diagonal mira hacia arriba o abajo |
| `PLAYER_HAS_JUMP` 🔘 (encendida) | Salta |
| `PLAYER_HAS_JETPAC` 🔘 | Vuela con un jetpac |
| `PLAYER_AUTO_JUMP` 🔘 | Salta solo |
| `PLAYER_SWIMS` 🔘 | Nada |
| `PLAYER_JUMP_TYPE_MK2` 🔘 | Salto de **MK2**. Va con `PLAYER_HAS_JUMP` |
| `PLAYER_STEPS_ON_ENEMS` 🔘 | Pisar enemigos los mata |
| `PLAYER_STEPS_STRICT` 🔘 | Sólo si caes con ganas, más rápido que `PLAYER_VY_FALLING_MIN` |
| `PLAYER_STEPS_MIN_KILLABLE` 🔘 | Sólo a los de ese tipo o mayor. `0xff`, a ninguno |
| `PLAYER_SAFE_LANDING` 🔘 | Al pisar a uno que sube, se da la vuelta y no te da al caer |
| `PLAYER_SPINS` 🔘 | Se hace una bola al saltar, o con abajo en carrera, y mata al tocar. Necesita las celdas `CELL_SPIN_CYCLE` |

Si enciendes varios movimientos, se empieza por el primero de esta lista: salto, jetpac, salto automático, nadar. Se cambia con `vertical_engine_type`.

## Marcador y textos

| Directiva | Qué hace |
|---|---|
| `LIFE_X`, `OBJECTS_X`, `KEYS_X` | Encendidas, se enseña ese dato. El valor da igual, y las `_Y` no se usan |
| `KILLED_X`, `KILLED_Y` 🔘 | Enemigos eliminados. Necesita que puedan morir |
| `AMMO_X`, `AMMO_Y` 🔘 | Balas. Necesita `MAX_AMMO` y que definas `HUD_TILE_AMMO` |
| `OBJECTS_REMAINING` 🔘 | Los objetos que faltan, en vez de los que llevas |
| `HS_INV_X`, `HS_INV_Y` 🔘 | Dónde se ve el objeto que llevas. Necesita las dos, y `ENABLE_EASY_OBJECTS` o `ENABLE_ONLY_ONE_OBJECT` |
| `HUD_X`, `HUD_Y` (8, 8) | Posición del marcador, en píxeles |
| `HUD_SHOW_FRAMES` (250) | Cuánto se queda. Máximo 255 |
| `HUD_TILE_LIFE`, `HUD_TILE_KEYS`, `HUD_TILE_KILLED`, `HUD_TILE_OBJECTS`, `HUD_TILE_EQUAL`, `HUD_TILE_DIGITS` | Qué sprite es cada cosa. Salen de `hud_spr.png` |
| `LINE_OF_TEXT`, `LINE_OF_TEXT_X` 🔘 | Fila y columna para los textos del *scripting*. No vale con scroll |
| `ENABLE_TEXT_BOX` 🔘 | Cajas de texto. [Capítulo 7](./tutorial-cap07.md#que-hablen) |
| `TEXTBOX_Y` (6) | En qué fila de caracteres empieza la caja |
| `TEXT_BOX_FRAME_TILE_OFFSET` (0x20) | Primero de los 9 tiles del marco |
| `TEXT_BOX_WITH_PORTRAITS` 🔘 (encendida) | Con retrato: `rdd` es una celda de `spr_hs` |
| `TEXT_BOX_DIALOGUES` 🔘 (encendida) | Añade `textbox_dialogue_do (desde, hasta)`. Los textos, en `assets/dialogues.h` |

## Valores de movimiento

### En vertical

| Directiva | Qué es |
|---|---|
| `PLAYER_G` (16) | Gravedad |
| `PLAYER_VY_FALLING_MAX` (256) | Velocidad máxima al caer |
| `PLAYER_VY_FALLING_MIN` (64) | La usa `PLAYER_STEPS_STRICT` |
| `PLAYER_VY_JUMP_INITIAL` (64) | Velocidad al empezar el salto |
| `PLAYER_AY_JUMP` (16) | Impulso mientras se aprieta, que se va gastando en 16 cuadros |
| `PLAYER_VY_JUMP_MAX` (256) | Velocidad máxima al subir |
| `PLAYER_VY_JUMP_INITIAL_TRAMPOLINE` (128) | Lo mismo en un trampolín |
| `PLAYER_AY_UNTHRUST` (8) | Salto automático: lo que frena pulsar abajo |
| `PLAYER_AY_JETPAC` (32), `PLAYER_VY_JETPAC_MAX` (256) | Jetpac: empuje y velocidad máxima. El empuje tiene que ganar a la gravedad |
| `PLAYER_AY_SWIM` (8), `PLAYER_VY_SWIM_MAX` (64) | Nadar |
| `PLAYER_AY_FLOAT` (16), `PLAYER_VY_FLOAT_MAX` (256) | En la corriente de una hélice |
| `PLAYER_VY_LADDERS` (96) | En las escaleras |
| `PLAYER_VY_SINKING` (2) | En las arenas movedizas |

Con `PLAYER_JUMP_TYPE_MK2`:

| Directiva | Qué es |
|---|---|
| `PLAYER_VY_MK2_JUMP_INITIAL` (208) | Velocidad al empezar |
| `PLAYER_G_MK2_JUMPING` (4) | Gravedad mientras se aprieta |
| `PLAYER_VY_MK2_JUMP_A_STEPS` (16) | Durante cuántos cuadros |
| `PLAYER_VY_MK2_JUMP_RELEASE` (96) | A lo que se frena si sueltas |
| `PLAYER_VY_MK2_JUMP_INITIAL_TRAMPOLINE` (296), `PLAYER_VY_MK2_TRAMPOLINE_A_STEPS` (32) | En los trampolines |

### En horizontal

En vista genital valen para las cuatro direcciones.

| Directiva | Qué es |
|---|---|
| `PLAYER_VX_MAX` (128) | Velocidad máxima |
| `PLAYER_AX` (8), `PLAYER_RX` (8) | Aceleración y frenada. Mejor si dividen a la máxima |
| `PLAYER_AX_ICE` (4), `PLAYER_RX_ICE` (2) | Lo mismo en el hielo |
| `PLAYER_VX_CONVEYORS` (64) | Velocidad de las cintas |
| `PLAYER_VX_MIN` | A partir de aquí se anima como que anda |
| `PLAYER_V_REBOUND` (224) | Con la que te despiden los pinchos y los golpes |

## Celdas

`CELL_FACING_RIGHT` y `CELL_FACING_LEFT` (0 y 6) dicen dónde empieza cada lado en `spr_player`. El motor las usa. En vista genital hay además `CELL_FACING_UP` y `CELL_FACING_DOWN`.

Las demás son nombres cómodos para tu `player_frame_selector.h`, y el motor **no las mira**. La plantilla usa `CELL_IDLE`, `CELL_WALK_CYCLE` y `CELL_AIRBORNE`. El resto están para cuando añadas dibujos: `CELL_WALK_INIT`, `CELL_PUSHING`, `CELL_USE`, `CELL_SPIN_CYCLE`, `CELL_ASCENDING`, `CELL_DESCENDING`, `CELL_SWIM_CYCLE`, `CELL_PUNCHING`, `CELL_KICKING`, `CELL_HIT`, `CELL_CLIMB_CYCLE` y `CELL_CLIMB_HALF`.

## Música y efectos

`MUSIC_INGAME` y `MUSIC_TITLE` son los nombres de `res.lst`. [Capítulo 8](./tutorial-cap08.md).

El número de cada efecto es su posición en `res.lst`.

| Directiva | Suena… |
|---|---|
| `SFX_START` (0), `SFX_FANFARE` (19) | Nunca. Para ti |
| `SFX_TILE` (1) | Al abrir un cerrojo, empujar una caja o soltar un objeto |
| `SFX_OBJECT` (2) | Al coger algo |
| `SFX_USE` (3) | Con una recarga, o al usar un objeto |
| `SFX_TRAMPOLINE` (3) | En un trampolín |
| `SFX_PHIT` (4) | Cuando te dan |
| `SFX_DUMMY1` (5) | Al desaparecer una bala |
| `SFX_ENHIT` (6) | Al acertarle a un enemigo |
| `SFX_DUMMY2` (7) | Al hacerte una bola en carrera |
| `SFX_JUMP` (8) | Al saltar |
| `SFX_BULLET` (9), `SFX_COCO` (10) | Al disparar tú, o ellos |
| `SFX_SPRING` (11) | Al salir unos pinchos, o acabarse un resonador |
| `SFX_COUNT` (12) | Con las cuentas atrás |
| `SFX_BREAKH` (13), `SFX_BREAKB` (17) | Al romper un bloque |
| `SFX_HITTER` (14) | Al dar un puñetazo o una patada |
| `SFX_STEPON` (15) | Al pisar a un enemigo, y cuando cae una cuchilla |
| `SFX_FLOAT` (16) | Al entrar en una corriente de aire, y con los saltarines |
| `SFX_RING` (18) | Al coger un tile |

## Para ir más rápido

Partes del motor reescritas en ensamble. Hacen lo mismo que las de C, pero no saben todos los trucos. Si tu configuración usa alguno que no saben, **no compila y te lo dice**. Entonces apágala.

| Directiva | Qué acelera |
|---|---|
| `ENEMS_MOVE_ASM` 🔘 | Los enemigos. Necesita que puedan morir |
| `COCOS_DO_ASM` 🔘 (encendida) | Los tiros enemigos |
| `PLAYER_MOVE_ASM` 🔘 | No está en la plantilla. El protagonista. Sólo con el salto MK2, y sin escaleras, hielo, arenas ni hélices |
| `BULLETS_MOVE_ASM` 🔘 | No está en la plantilla. Tus tiros. Sin `PLAYER_BULLET_LIFE` ni `PLAYER_BULLET_FLICKERS` |

La plantilla va a 50 cuadros por segundo sin despeinarse. Esto es para cuando la llenes.

## Recuerdos de la NES

Están en el archivo, pero en la Master System **no hacen nada**: `GAME_AREA_TOP`, `GAME_AREA_MIDDLE`, `GAME_AREA_BOTTOM`, `GAME_AREA_CUSTOM`, `DOUBLE_BOUNCE`, `TIMER_X`, `TIMER_Y`, y las paletas sueltas `SHINES_PALETTE`, `RESONATOR_PALETTE`, `COCO_PALETTE` y `BULLET_PALETTE`, porque aquí todos los sprites comparten una.

[Índice](./README.md) · [Los ganchos](./ganchos.md)
