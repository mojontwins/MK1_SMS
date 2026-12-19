# Capítulo 7: Título, marcador y textos

## La portada

Nuestro güego empieza con unas letras azules sobre fondo negro. Es honrado, pero no da ganas de jugar. En este capítulo arreglamos la **pantalla de título**, ponemos el **marcador** a nuestro gusto y hacemos que los personajes **hablen**.

Por primera vez vamos a tocar archivos de código, los de `dev/my/`. Es poquito y casi todo es copiar y pegar. Haz una copia de tu güego antes y piérdele el miedo.

## `pres.h`

Todas las pantallas que no son de jugar están en `dev/my/pres.h`: el título, el `NIVEL 1`, el `GAME OVER!` y el `LO LOGRASTE!!!`. Dentro hay una función, `pres`, que recibe cuál toca. (El texto de `NIVEL 1` es el único que vive fuera: está en `l_names`, en `assets/levelset.h`, porque cada nivel tiene el suyo.) Este es el trozo del título:

```c
case PRES_TITLE:
	_x = 10; _y = 8;  pr_str ((unsigned char *) "LALA PROLOGUE");
	_x = 9;  _y = 14; pr_str ((unsigned char *) "PULSA BOTON 1!");
	_x = 5;  _y = 22; pr_str ((unsigned char *) "@ 2016 THE MOJON TWINS");
	music_play (MUSIC_TITLE);
	break;
```

Se entiende solo: en `_x` y en `_y` pones dónde, y `pr_str` escribe. Lo de `(unsigned char *)` es una manía del compilador. Cópialo y no le des más vueltas.

Las coordenadas van en **caracteres de 8×8**. La pantalla tiene **32 de ancho y 24 de alto**:

![La pantalla de título con su rejilla](./img/07_rejilla.png)

Para centrar un texto, a 32 le restas las letras que tiene y lo divides entre 2. `LALA PROLOGUE` son 13 letras: (32 − 13) / 2 = 9 y medio. Le hemos puesto 10 porque nos apetecía.

Si metes un `%` en el texto, **salta a la línea siguiente** y sigue escribiendo en la misma columna.

### Las letras

La fuente está en `gfx/font.png` y tiene 64 caracteres:

![La fuente, con la tecla que saca cada dibujo](./img/07_fuente.png)

Debajo de cada dibujo está la tecla que lo saca. Las de amarillo son las que engañan:

| Para que salga… | escribe… |
|---|---|
| **©** | `@` |
| **Ñ** | `\\` (dos barras, que en C una sola significa otra cosa) |
| **¡** | `^` |
| **¿** | `_` |
| Un corazón | `#` |

No hay minúsculas ni tildes. Si las necesitas, los huecos que no uses son tuyos: píntales encima en `font.png`. El `%` no, que es el salto de línea.

### Poniéndola bonita

La portada no tiene por qué ser sólo texto. Puedes usar **los tiles del güego** y **los sprites**. Cambia la línea de `LALA PROLOGUE` por esto:

```c
_x = 10; _y = 5;  pr_str ((unsigned char *) "LALA PROLOGUE");

// El suelo, de ladrillos
c_ts_tmaps = ts0_tmaps;
for (gpit = 0; gpit < 32; gpit += 2) {
	_x = gpit; _y = 18; _t = 1; draw_tile ();
}

// Una mesa, una vasija y una lápida
_x = 6;  _y = 16; _t = 11; draw_tile ();
_x = 22; _y = 16; _t = 12; draw_tile ();
_x = 26; _y = 16; _t = 8;  draw_tile ();

// Lala, y una piruleta encima de la mesa
oam_index = oam_meta_spr (124, 128, 0, spr_player [CELL_IDLE]);
oam_index = oam_meta_spr (48, 112, oam_index, spr_hs [1]);
oam_hide_rest (oam_index);
```

Por partes:

* `c_ts_tmaps = ts0_tmaps;` le dice al motor qué tileset vamos a usar. Durante el güego lo hace él, pero aquí todavía no ha empezado.
* `draw_tile ()` pinta el tile `_t` en `_x`, `_y`. Las coordenadas siguen siendo en caracteres, y un tile son 2×2. Por eso el bucle va de dos en dos.
* `oam_meta_spr` pinta un sprite. Se le dice la X, la Y, por dónde va la cuenta de sprites y qué dibujo. Estas coordenadas sí son en **píxeles**. Devuelve por dónde va la cuenta, y eso se lo das al siguiente.
* `oam_hide_rest` esconde todos los que no hemos usado. Va **siempre** al final.

![Dos portadas](./img/07_titulos.png)

La de la izquierda es esta. La de la derecha es la siguiente.

### Con un dibujo

Si prefieres dibujarla entera, `smsgfx` sabe tragarse una pantalla completa. Tiene que ser un `png` de **256×192**. Hay uno de ejemplo, para que pruebes, en [`docs/es/ejemplos/cap07/titulo.png`](./ejemplos/cap07/titulo.png). Cópialo a tu carpeta `gfx`.

Son tres pasos. Primero, en `gfx/gfx.spt`, justo **antes** de la parte de los sprites:

```
OPEN titulo.png
SCREEN titulo, 0, 0, 32, 24, ../dev/data/titulo_nt.bin RLE
```

Segundo, al final de `dev/res.lst`, que es la lista de lo que va al cartucho:

```
titulo_nt   data/titulo_nt.bin      group=gfx
```

Y tercero, en `pres.h`, cambia la línea de `LALA PROLOGUE` por:

```c
lib_unrle_vram (LIB_TITULO_NT, 0x3800);
```

Los textos y los sprites que pongas **después** salen encima del dibujo.

Dos cosas que hay que saber antes de ponerse a dibujar como un loco:

* El dibujo comparte la **paleta** con el tileset. Entre los dos, 16 colores.
* También comparte la **memoria**. Caben 256 patrones de fondo de 8×8, y entre la fuente y los tiles ya gastamos 122. Una pantalla completa son 768 trocitos, así que tiene que haber muchos **repetidos**: fondos lisos, ladrillos, letras con el mismo relleno. El conversor se da cuenta de los repetidos él solo, aunque estén del revés. Al compilar te dice cuántos llevas.

Si necesitas un portadón sin repetir nada, se puede hacer que el título traiga sus propios gráficos y cargar luego los del güego. Cheril lo hace, y lo veremos en el capítulo 14.

## El marcador

En la Master System, el güego ocupa la pantalla entera. No hay una franja para el marcador, como en el Spectrum. Lo nuestro es un **marcador dinámico**: cuatro sprites que enseñan **lo último que ha cambiado** y se esconden al rato.

Se configura en la sección **III** de `config.h`:

```c
#define HUD_X					8		// Screen pixels
#define HUD_Y					8
#define HUD_SHOW_FRAMES			250		// ~5 seconds of game frames
```

Dónde sale, en píxeles, y cuánto se queda. 50 son un segundo, y el máximo es 255.

Y estas dicen **qué cosas se cuentan**:

| Directiva | Qué enseña |
|---|---|
| `LIFE_X` | La vida |
| `OBJECTS_X` | Los objetos |
| `KEYS_X` | Las llaves |
| `KILLED_X` | Los bichos que te has cargado |
| `AMMO_X` | Las balas |

El número que llevan al lado **da igual**. En la NES era la columna donde salía cada cosa, y aquí sólo cuenta que la línea esté encendida. Si no quieres que se enseñe la vida, ponle las barras a `LIFE_X`.

`AMMO_X` necesita además un dibujo para las balas, porque en `hud_spr.png` no hay ninguno. Puedes aprovechar el de los bichos, si no los cuentas: pinta una bala encima y añade `#define HUD_TILE_AMMO (HUD_FIRST + 2)`.

### Cuenta atrás

Con `OBJECTS_REMAINING` encendida, en vez de las piruletas que llevas salen **las que te faltan**. Es una tontería y cambia cómo se juega: 23 es una promesa y 1 es una amenaza.

![El marcador abajo, en el centro, y contando hacia atrás](./img/07_marcador.png)

Aquí está además recolocado, con `HUD_X` a 112 y `HUD_Y` a 176. Ponlo donde menos tape en **tu** mapa. En el nuestro, arriba a la izquierda casi siempre hay muro.

## Que hablen

Las **cajas de texto** son un marco que sale encima del güego, lo para, y espera a que pulses un botón. Sirven para dar instrucciones, para los diálogos y para los chistes malos.

### El marco

El marco se dibuja con **nueve tiles**, que tienen que estar en el tileset a partir del **32**:

![Los nueve tiles del marco](./img/07_marco.png)

O sea, que hay que añadirle una **tercera fila** a `ts.png`. La imagen pasa a medir 256×48. Para que no tengas que dibujarlo ahora, hay un [`ts.png` con el marco puesto](./ejemplos/cap07/ts.png) entre los ejemplos. Cópialo encima del tuyo si no habías cambiado los tiles. Si los habías cambiado, recorta de ahí la tercera fila y pégala.

En `gfx/gfx.spt`, di que ahora hay tres filas:

```
METATILES ts0, 0, 0, 16, 3
```

Y en el Aportador, `Archivo > Reimportar el tileset actual`, para que se entere.

### La caja

Ahora, en `config.h`:

```c
#define ENABLE_TEXT_BOX
#define TEXT_BOX_FRAME_TILE_OFFSET		0x20	// We need tiles in the active metatileset to draw the frame
//#define TEXT_BOX_WITH_PORTRAITS				// Draw spr_hs [rdd] if != 0 in the text box if defined
//#define TEXT_BOX_DIALOGUES					// Add code for dialogues
```

`0x20` es 32 en hexadecimal: el primer tile del marco. Las otras dos las apagamos de momento.

Desde ese momento, sacar un texto son dos líneas:

```c
gp_gen = (unsigned char *) "HOLA, LALA.";
textbox_do ();
```

Caben **6 líneas de 20 letras**. Se cambia de línea con `%`, y si te pasas de 20 el texto se come el marco y sigue por la pantalla adelante. No avisa, así que cuenta.

¿Y dónde se ponen esas dos líneas? Donde quieras que hable. Hagamos que salga un mensaje **al empezar el güego**. Hay que tocar tres archivos de `dev/my/`:

En `extra_vars.h`, una variable para acordarnos de si ya hemos saludado:

```c
unsigned char saludo;
```

En `extra_inits.h`, que se ejecuta al empezar el nivel:

```c
saludo = 1;
```

Y en `extra_checks.h`, que se ejecuta **en cada cuadro**:

```c
if (saludo) {
	saludo = 0;
	oam_hide_rest (0);
	gp_gen = (unsigned char *) "AQUI HUELE A%PIRULETA DE FRESA.%%_O ES LA VASIJA?";
	textbox_do ();
}
```

`oam_hide_rest (0)` esconde los sprites, que si no, pasan **por encima** de la caja.

![Cajas de texto](./img/07_cajas.png)

### Diálogos, con caretos

Para conversaciones hay algo más cómodo. Enciende las dos directivas que habíamos apagado, y abre `dev/assets/dialogues.h`:

```c
// Who speaks in each one: a cell of spr_hs (assets/metasprites.h), 0 = nobody
const unsigned char dialogue_portraits [] = {
	0, 1
};

// What they say
const unsigned char * const dialogue_texts [] = {
	"HOLA, LALA.",
	"SOY UNA PIRULETA.%COGEME."
};
```

Son dos listas emparejadas: quién habla y qué dice. El «quién» es un dibujo de la tabla `spr_hs`, la de los objetos, en `metasprites.h`. El 0 es nadie. Si quieres que hable una araña, añádela al final de esa tabla:

```c
const unsigned char * const spr_hs [] = {
	0, ssit_02, ssit_01, ssit_00, ssen_00_a
};
```

Y ya es la número 4. Con retrato, las líneas son de **18 letras**, porque el careto ocupa sitio.

Para soltar la conversación entera, en lugar de las dos líneas de antes:

```c
textbox_dialogue_do (0, 1);
```

Del diálogo 0 al 1, uno detrás de otro, cada uno con su botón.

## Vamos al lío

### 1. Firma tu obra

Cambia el título, el año y el autor. Y el `NIVEL 1` y el `GAME OVER!`, por algo con gracia. Es tu güego, y lo primero que se lee es tu nombre.

### 2. Una escena

Con `draw_tile` y `oam_meta_spr`, monta una portada que cuente algo. Un consejo: pon al protagonista **y** lo que busca. Con eso ya hay historia.

### 3. El aviso

Haz que el mensaje salga al **entrar en una pantalla concreta**, la 25 por ejemplo, y no al empezar. Es cambiar una línea de `extra_checks.h`:

```c
if (saludo && n_pant == 25) {
```

`n_pant` es la pantalla en la que estás. Acabas de programar un evento. Pequeñito, pero evento.

## Resumiendo

* Las pantallas de texto están en `my/pres.h`, y se escribe con `_x`, `_y` y `pr_str`.
* Los tiles se pintan en **caracteres**. Los sprites, en **píxeles**.
* El marcador enseña lo último que cambió. Se configura en `HUD_*`.
* Cajas de texto: nueve tiles desde el 32, `gp_gen` y `textbox_do ()`. 6 líneas de 20.
* Ñ es `\\`, © es `@`, ¡ es `^` y ¿ es `_`.

Ya se ve y ya se lee. Falta que suene.

[← Capítulo 6: `config.h`](./tutorial-cap06.md) · [Índice](./README.md) · [Capítulo 8: Música y efectos →](./tutorial-cap08.md)
